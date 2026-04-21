#include "pch.h"

#include "Runtime/NativePlaybackRequestContract.h"
#include "Shell/Playback/PlaybackNonFatalDiagnostics.h"
#include "Shell/Playback/Backends/WindowsMediaPlaybackService.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.Storage.h>

namespace
{
using Stereo2Spatial::NativePlaybackCompletionCallback;
using Stereo2Spatial::NativePlaybackProgress;
using Stereo2Spatial::NativePlaybackProgressCallback;
using Stereo2Spatial::NativePlaybackRequest;
using Stereo2Spatial::NativePlaybackResult;
using Stereo2Spatial::NativePlaybackSessionKind;
using Stereo2Spatial::ResolvedNativePlaybackRequest;
using winrt::Microsoft::UI::Dispatching::DispatcherQueue;
using winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer;
using winrt::Windows::Foundation::TimeSpan;
namespace MediaCore = winrt::Windows::Media::Core;
namespace MediaPlayback = winrt::Windows::Media::Playback;
namespace Storage = winrt::Windows::Storage;

constexpr std::string_view kBackend = "windows_media";
constexpr std::string_view kLayout = "managed_file";
constexpr NativePlaybackSessionKind kSessionKind = NativePlaybackSessionKind::Artifact;

TimeSpan TimeSpanFromSeconds(double seconds)
{
    auto const clampedSeconds = std::max(seconds, 0.0);
    return TimeSpan{static_cast<int64_t>(clampedSeconds * 10'000'000.0)};
}

double SecondsFromTimeSpan(TimeSpan const& value)
{
    return static_cast<double>(value.count()) / 10'000'000.0;
}
} // namespace

namespace Stereo2Spatial
{
struct WindowsMediaPlaybackService::Impl : std::enable_shared_from_this<WindowsMediaPlaybackService::Impl>
{
    explicit Impl(DispatcherQueue const& dispatcherQueueValue) : dispatcherQueue(dispatcherQueueValue)
    {
    }

    DispatcherQueue dispatcherQueue{nullptr};
    DispatcherQueueTimer progressTimer{nullptr};
    MediaPlayback::MediaPlayer player{nullptr};
    NativePlaybackProgressCallback progressCallback;
    NativePlaybackCompletionCallback completionCallback;
    std::filesystem::path activeAudioPath;
    winrt::event_token mediaOpenedToken{};
    winrt::event_token mediaEndedToken{};
    winrt::event_token mediaFailedToken{};
    winrt::event_token currentStateChangedToken{};
    bool eventsRegistered = false;
    bool timerRegistered = false;
    bool active = false;
    bool mediaOpened = false;
    bool shutdownRequested = false;
    uint64_t sessionId = 0;
    double volume = 1.0;
    PlaybackNonFatalWarningState warningState;

    void ReportNonFatalWarning(
        PlaybackNonFatalWarningId const warningId,
        winrt::hresult_error const& error)
    {
        ReportPlaybackNonFatalWarningOnce(warningState, warningId, error);
    }

    void ReportNonFatalWarning(
        PlaybackNonFatalWarningId const warningId,
        std::exception const& error)
    {
        ReportPlaybackNonFatalWarningOnce(warningState, warningId, error);
    }

    void ReportNonFatalUnknownWarning(
        PlaybackNonFatalWarningId const warningId)
    {
        ReportPlaybackNonFatalUnknownWarningOnce(warningState, warningId);
    }

    bool TryReleasePlayerSource(PlaybackNonFatalWarningId const warningId) noexcept
    {
        if (!player)
        {
            return true;
        }

        try
        {
            player.Source(nullptr);
            return true;
        }
        catch (winrt::hresult_error const& error)
        {
            ReportNonFatalWarning(warningId, error);
        }
        catch (std::exception const& error)
        {
            ReportNonFatalWarning(warningId, error);
        }
        catch (...)
        {
            ReportNonFatalUnknownWarning(warningId);
        }

        return false;
    }

    bool TryPausePlayer(PlaybackNonFatalWarningId const warningId) noexcept
    {
        if (!player)
        {
            return true;
        }

        try
        {
            player.Pause();
            return true;
        }
        catch (winrt::hresult_error const& error)
        {
            ReportNonFatalWarning(warningId, error);
        }
        catch (std::exception const& error)
        {
            ReportNonFatalWarning(warningId, error);
        }
        catch (...)
        {
            ReportNonFatalUnknownWarning(warningId);
        }

        return false;
    }

    double TryReadPlayerDurationSeconds() noexcept
    {
        if (!player)
        {
            return 0.0;
        }

        try
        {
            return SecondsFromTimeSpan(player.NaturalDuration());
        }
        catch (winrt::hresult_error const& error)
        {
            ReportNonFatalWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultDurationUnavailable,
                error);
        }
        catch (std::exception const& error)
        {
            ReportNonFatalWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultDurationUnavailable,
                error);
        }
        catch (...)
        {
            ReportNonFatalUnknownWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultDurationUnavailable);
        }

        return 0.0;
    }

    double TryReadPlayerPositionSeconds() noexcept
    {
        if (!player)
        {
            return 0.0;
        }

        try
        {
            return SecondsFromTimeSpan(player.Position());
        }
        catch (winrt::hresult_error const& error)
        {
            ReportNonFatalWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultPositionUnavailable,
                error);
        }
        catch (std::exception const& error)
        {
            ReportNonFatalWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultPositionUnavailable,
                error);
        }
        catch (...)
        {
            ReportNonFatalUnknownWarning(
                PlaybackNonFatalWarningId::WindowsMediaResultPositionUnavailable);
        }

        return 0.0;
    }

    void EnsurePlayer()
    {
        if (player)
        {
            return;
        }

        player = MediaPlayback::MediaPlayer();
        player.CommandManager().IsEnabled(false);
        player.Volume(volume);

        auto weak = weak_from_this();
        mediaOpenedToken = player.MediaOpened(
            [weak](MediaPlayback::MediaPlayer const&, winrt::Windows::Foundation::IInspectable const&)
            {
                if (auto self = weak.lock())
                {
                    self->dispatcherQueue.TryEnqueue([weak]()
                                                     {
                            if (auto inner = weak.lock())
                            {
                                inner->OnMediaOpened();
                            } });
                }
            });
        mediaEndedToken = player.MediaEnded(
            [weak](MediaPlayback::MediaPlayer const&, winrt::Windows::Foundation::IInspectable const&)
            {
                if (auto self = weak.lock())
                {
                    self->dispatcherQueue.TryEnqueue([weak]()
                                                     {
                            if (auto inner = weak.lock())
                            {
                                inner->OnMediaEnded();
                            } });
                }
            });
        mediaFailedToken = player.MediaFailed(
            [weak](MediaPlayback::MediaPlayer const&, MediaPlayback::MediaPlayerFailedEventArgs const& args)
            {
                if (auto self = weak.lock())
                {
                    auto const errorMessage = winrt::to_string(args.ErrorMessage());
                    self->dispatcherQueue.TryEnqueue([weak, errorMessage]()
                                                     {
                            if (auto inner = weak.lock())
                            {
                                inner->OnMediaFailed(errorMessage);
                            } });
                }
            });
        currentStateChangedToken = player.CurrentStateChanged(
            [weak](MediaPlayback::MediaPlayer const&, winrt::Windows::Foundation::IInspectable const&)
            {
                if (auto self = weak.lock())
                {
                    self->dispatcherQueue.TryEnqueue([weak]()
                                                     {
                            if (auto inner = weak.lock())
                            {
                                inner->OnCurrentStateChanged();
                            } });
                }
            });
        eventsRegistered = true;
    }

    void EnsureProgressTimer()
    {
        if (progressTimer)
        {
            return;
        }

        progressTimer = dispatcherQueue.CreateTimer();
        progressTimer.Interval(std::chrono::milliseconds{250});
        progressTimer.IsRepeating(true);
        auto weak = weak_from_this();
        progressTimer.Tick([weak](auto&&, auto&&)
                           {
                if (auto self = weak.lock())
                {
                    self->EmitCurrentTransportProgress(false);
                } });
        timerRegistered = true;
    }

    void Shutdown()
    {
        shutdownRequested = true;
        StopInternal(false);

        if (progressTimer)
        {
            progressTimer.Stop();
            progressTimer = nullptr;
        }
        timerRegistered = false;

        if (player)
        {
            if (eventsRegistered)
            {
                player.MediaOpened(mediaOpenedToken);
                player.MediaEnded(mediaEndedToken);
                player.MediaFailed(mediaFailedToken);
                player.CurrentStateChanged(currentStateChangedToken);
            }

            TryReleasePlayerSource(
                PlaybackNonFatalWarningId::WindowsMediaShutdownSourceReleaseFailed);

            player = nullptr;
        }

        eventsRegistered = false;
    }

    void ResetSessionState()
    {
        active = false;
        mediaOpened = false;
        activeAudioPath.clear();
        progressCallback = {};
        completionCallback = {};
        if (progressTimer)
        {
            progressTimer.Stop();
        }
    }

    void StopInternal(bool emitCompletion)
    {
        if (!player)
        {
            ResetSessionState();
            return;
        }

        auto result = BuildResult(true);

        TryPausePlayer(PlaybackNonFatalWarningId::WindowsMediaStopPauseFailed);
        TryReleasePlayerSource(
            PlaybackNonFatalWarningId::WindowsMediaStopSourceReleaseFailed);

        auto completion = completionCallback;
        ResetSessionState();
        ++sessionId;

        if (emitCompletion && completion)
        {
            completion(result);
        }
    }

    NativePlaybackResult BuildResult(bool stopped)
    {
        NativePlaybackResult result;
        result.canonicalAudioPath = activeAudioPath;
        result.backend = std::string(kBackend);
        result.layout = std::string(kLayout);
        result.sessionKind = NativePlaybackSessionKindToken(kSessionKind);
        result.stopped = stopped;
        if (player)
        {
            result.durationSeconds = TryReadPlayerDurationSeconds();
            result.playbackPositionSeconds = TryReadPlayerPositionSeconds();
        }

        return result;
    }

    void EmitProgress(
        std::string headline,
        std::string detail,
        std::string phase,
        std::string severity = "info")
    {
        if (!progressCallback)
        {
            return;
        }

        progressCallback(NativePlaybackProgress{
            .headline = std::move(headline),
            .detail = std::move(detail),
            .phase = std::move(phase),
            .severity = std::move(severity),
            .backend = std::string(kBackend),
            .layout = std::string(kLayout),
            .sessionKind = NativePlaybackSessionKindToken(kSessionKind),
        });
    }

    void EmitCurrentTransportProgress(bool force)
    {
        if (!active || !player || !progressCallback)
        {
            return;
        }

        auto const currentState = player.CurrentState();
        if (!force &&
            currentState != MediaPlayback::MediaPlayerState::Playing &&
            currentState != MediaPlayback::MediaPlayerState::Paused)
        {
            return;
        }

        auto transportState = std::string(
            NativePlaybackTransportStateToken(
                NativePlaybackTransportState::Starting));
        auto headline = std::string{"Starting Playback"};
        auto detail = std::string{"Opening Windows media playback."};
        auto canPause = false;
        auto canResume = false;
        auto canSeek = false;
        auto canStop = false;
        auto const positionSeconds = TryReadPlayerPositionSeconds();
        auto const durationSeconds = TryReadPlayerDurationSeconds();

        if (currentState == MediaPlayback::MediaPlayerState::Playing)
        {
            transportState = std::string(
                NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Playing));
            headline = "Playback Progress";
            detail = "Rendering through Windows media playback.";
            canPause = true;
            canSeek = mediaOpened;
            canStop = true;
        }
        else if (currentState == MediaPlayback::MediaPlayerState::Paused)
        {
            transportState = std::string(
                NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Paused));
            headline = "Playback Paused";
            detail = "Playback is paused. Resume or seek from the player controls.";
            canResume = true;
            canSeek = mediaOpened;
            canStop = true;
        }
        else if (currentState == MediaPlayback::MediaPlayerState::Stopped ||
                 currentState == MediaPlayback::MediaPlayerState::Closed)
        {
            transportState = std::string(
                NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Starting));
            headline = "Starting Playback";
            detail = "Opening Windows media playback.";
        }

        progressCallback(NativePlaybackProgress{
            .headline = std::move(headline),
            .detail = std::move(detail),
            .phase = "playback",
            .severity = "info",
            .transportState = std::move(transportState),
            .backend = std::string(kBackend),
            .layout = std::string(kLayout),
            .sessionKind = NativePlaybackSessionKindToken(kSessionKind),
            .positionSeconds = positionSeconds,
            .durationSeconds = durationSeconds,
            .canPause = canPause,
            .canResume = canResume,
            .canSeek = canSeek,
            .canStop = canStop,
        });
    }

    void OnMediaOpened()
    {
        if (!active || !player)
        {
            return;
        }

        mediaOpened = true;
        if (progressTimer)
        {
            progressTimer.Start();
        }
        EmitCurrentTransportProgress(true);
    }

    void OnMediaEnded()
    {
        if (!active)
        {
            return;
        }

        auto completion = completionCallback;
        auto result = BuildResult(false);

        TryReleasePlayerSource(
            PlaybackNonFatalWarningId::WindowsMediaCompletionSourceReleaseFailed);

        ResetSessionState();
        ++sessionId;

        if (completion)
        {
            completion(result);
        }
    }

    void OnMediaFailed(std::string const& errorMessage)
    {
        if (!active)
        {
            return;
        }

        TryReleasePlayerSource(
            PlaybackNonFatalWarningId::WindowsMediaFailureSourceReleaseFailed);

        auto callback = progressCallback;
        ResetSessionState();
        ++sessionId;

        if (callback)
        {
            callback(NativePlaybackProgress{
                .headline = "Playback Failed",
                .detail = errorMessage.empty()
                              ? "Windows media playback failed to open the selected file."
                              : errorMessage,
                .phase = "playback",
                .severity = "error",
                .transportState = std::string(NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Failed)),
                .backend = std::string(kBackend),
                .layout = std::string(kLayout),
                .sessionKind = NativePlaybackSessionKindToken(kSessionKind),
            });
        }
    }

    void OnCurrentStateChanged()
    {
        if (!active)
        {
            return;
        }

        EmitCurrentTransportProgress(true);
    }

    winrt::fire_and_forget StartPlaybackAsync(
        uint64_t expectedSessionId,
        std::filesystem::path audioPath)
    {
        auto lifetime = shared_from_this();

        Storage::StorageFile file{nullptr};
        try
        {
            file = co_await Storage::StorageFile::GetFileFromPathAsync(audioPath.wstring());
        }
        catch (winrt::hresult_error const& error)
        {
            auto detail = winrt::to_string(error.message());
            if (detail.empty())
            {
                detail = "Windows media playback could not open the selected file.";
            }
            dispatcherQueue.TryEnqueue([lifetime, expectedSessionId, detail]()
                                       {
                    if (!lifetime->shutdownRequested &&
                        lifetime->active &&
                        lifetime->sessionId == expectedSessionId)
                    {
                        lifetime->OnMediaFailed(detail);
                    } });
            co_return;
        }

        dispatcherQueue.TryEnqueue([lifetime, expectedSessionId, file]()
                                   {
                if (lifetime->shutdownRequested ||
                    !lifetime->active ||
                    lifetime->sessionId != expectedSessionId)
                {
                    return;
                }

                try
                {
                    lifetime->player.Source(MediaCore::MediaSource::CreateFromStorageFile(file));
                    lifetime->player.Play();
                }
                catch (winrt::hresult_error const& error)
                {
                    lifetime->ReportNonFatalWarning(
                        PlaybackNonFatalWarningId::WindowsMediaStartPlaybackFailed,
                        error);

                    auto detail = winrt::to_string(error.message());
                    if (detail.empty())
                    {
                        detail = "Windows media playback could not start the selected file.";
                    }

                    lifetime->OnMediaFailed(detail);
                }
                catch (std::exception const& error)
                {
                    lifetime->ReportNonFatalWarning(
                        PlaybackNonFatalWarningId::WindowsMediaStartPlaybackFailed,
                        error);
                    lifetime->OnMediaFailed(
                        error.what() == nullptr
                            ? "Windows media playback could not start the selected file."
                            : error.what());
                }
                catch (...)
                {
                    lifetime->ReportNonFatalUnknownWarning(
                        PlaybackNonFatalWarningId::WindowsMediaStartPlaybackFailed);
                    lifetime->OnMediaFailed(
                        "Windows media playback could not start the selected file.");
                } });
    }
};

WindowsMediaPlaybackService::WindowsMediaPlaybackService(
    DispatcherQueue const& dispatcherQueue) : m_impl(std::make_shared<Impl>(dispatcherQueue))
{
    m_impl->EnsurePlayer();
    m_impl->EnsureProgressTimer();
}

WindowsMediaPlaybackService::~WindowsMediaPlaybackService()
{
    if (m_impl)
    {
        m_impl->Shutdown();
    }
}

void WindowsMediaPlaybackService::Play(
    NativePlaybackRequest const& request,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackCompletionCallback const& completionCallback)
{
    if (!m_impl)
    {
        return;
    }

    ResolvedNativePlaybackRequest resolved;
    try
    {
        resolved = ResolveNativePlaybackRequest(request);
    }
    catch (std::exception const& exception)
    {
        if (progressCallback)
        {
            progressCallback(NativePlaybackProgress{
                .headline = "Playback Failed",
                .detail = exception.what(),
                .phase = "playback",
                .severity = "error",
                .transportState = std::string(NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Failed)),
                .backend = std::string(kBackend),
                .layout = std::string(kLayout),
                .sessionKind = NativePlaybackSessionKindToken(kSessionKind),
            });
        }
        return;
    }
    if (resolved.sessionKind != NativePlaybackSessionKind::Artifact)
    {
        if (progressCallback)
        {
            progressCallback(NativePlaybackProgress{
                .headline = "Playback Failed",
                .detail = "Windows media playback only supports single-artifact playback sessions.",
                .phase = "playback",
                .severity = "error",
                .transportState = std::string(NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Failed)),
                .backend = std::string(kBackend),
                .layout = std::string(kLayout),
                .sessionKind = NativePlaybackSessionKindToken(kSessionKind),
            });
        }
        return;
    }

    m_impl->EnsurePlayer();
    m_impl->EnsureProgressTimer();
    m_impl->StopInternal(false);
    m_impl->active = true;
    m_impl->mediaOpened = false;
    m_impl->progressCallback = progressCallback;
    m_impl->completionCallback = completionCallback;
    m_impl->activeAudioPath = resolved.canonicalAudioPath;
    ++m_impl->sessionId;

    m_impl->EmitProgress(
        "Loading Playback Source",
        "Opening the selected track through Windows media playback.",
        "playback");
    m_impl->EmitCurrentTransportProgress(true);

    m_impl->StartPlaybackAsync(m_impl->sessionId, m_impl->activeAudioPath);
}

void WindowsMediaPlaybackService::Stop()
{
    if (m_impl)
    {
        m_impl->StopInternal(true);
    }
}

void WindowsMediaPlaybackService::Pause()
{
    if (!m_impl || !m_impl->player || !m_impl->active)
    {
        return;
    }

    if (m_impl->TryPausePlayer(
            PlaybackNonFatalWarningId::WindowsMediaPauseCommandFailed))
    {
        m_impl->EmitCurrentTransportProgress(true);
    }
}

void WindowsMediaPlaybackService::Resume()
{
    if (!m_impl || !m_impl->player || !m_impl->active)
    {
        return;
    }

    try
    {
        m_impl->player.Play();
        m_impl->EmitCurrentTransportProgress(true);
    }
    catch (winrt::hresult_error const& error)
    {
        m_impl->ReportNonFatalWarning(
            PlaybackNonFatalWarningId::WindowsMediaResumeCommandFailed,
            error);
    }
    catch (std::exception const& error)
    {
        m_impl->ReportNonFatalWarning(
            PlaybackNonFatalWarningId::WindowsMediaResumeCommandFailed,
            error);
    }
    catch (...)
    {
        m_impl->ReportNonFatalUnknownWarning(
            PlaybackNonFatalWarningId::WindowsMediaResumeCommandFailed);
    }
}

void WindowsMediaPlaybackService::SeekToSeconds(double positionSeconds)
{
    if (!m_impl || !m_impl->player || !m_impl->active)
    {
        return;
    }

    try
    {
        m_impl->player.Position(TimeSpanFromSeconds(positionSeconds));
        m_impl->EmitCurrentTransportProgress(true);
    }
    catch (winrt::hresult_error const& error)
    {
        m_impl->ReportNonFatalWarning(
            PlaybackNonFatalWarningId::WindowsMediaSeekCommandFailed,
            error);
    }
    catch (std::exception const& error)
    {
        m_impl->ReportNonFatalWarning(
            PlaybackNonFatalWarningId::WindowsMediaSeekCommandFailed,
            error);
    }
    catch (...)
    {
        m_impl->ReportNonFatalUnknownWarning(
            PlaybackNonFatalWarningId::WindowsMediaSeekCommandFailed);
    }
}

void WindowsMediaPlaybackService::SetVolume(double volume)
{
    if (!m_impl)
    {
        return;
    }

    m_impl->volume = std::clamp(volume, 0.0, 1.0);
    if (m_impl->player)
    {
        m_impl->player.Volume(m_impl->volume);
    }
}

double WindowsMediaPlaybackService::Volume() const
{
    return m_impl ? m_impl->volume : 1.0;
}

bool WindowsMediaPlaybackService::IsPlaying() const
{
    return m_impl &&
           m_impl->active &&
           m_impl->player &&
           m_impl->player.CurrentState() == MediaPlayback::MediaPlayerState::Playing;
}

bool WindowsMediaPlaybackService::IsPaused() const
{
    return m_impl &&
           m_impl->active &&
           m_impl->player &&
           m_impl->player.CurrentState() == MediaPlayback::MediaPlayerState::Paused;
}
} // namespace Stereo2Spatial
