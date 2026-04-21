#include "pch.h"

#include "Diagnostics/DiagnosticsService.h"
#include "NativePlaybackRequestContract.h"
#include "NativePlaybackService.Shared.h"

#include <algorithm>
#include <cmath>

namespace Stereo2Spatial
{
NativePlaybackService::NativePlaybackService() : m_workerThread([this]()
                                                                { WorkerMain(); })
{
}

NativePlaybackService::~NativePlaybackService()
{
    {
        std::lock_guard const lock(m_mutex);
        m_shutdownRequested = true;
        if (m_activeStopRequested)
        {
            m_activeStopRequested->store(true);
        }
        m_pendingPlayback.reset();
    }
    m_conditionVariable.notify_all();
    if (m_workerThread.joinable())
    {
        m_workerThread.join();
    }
}

void NativePlaybackService::Play(
    NativePlaybackRequest const& request,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackCompletionCallback const& completionCallback)
{
    {
        std::lock_guard const lock(m_mutex);
        m_pausedPlayback.reset();
        m_isPaused = false;
        m_pendingPlayback = std::make_unique<PendingPlayback>(PendingPlayback{
            .request = request,
            .progressCallback = progressCallback,
            .completionCallback = completionCallback,
        });
        if (m_activeStopRequested)
        {
            m_interruptAction = InterruptAction::Replace;
            m_activeStopRequested->store(true);
        }
    }
    m_conditionVariable.notify_all();
}

void NativePlaybackService::Stop()
{
    NativePlaybackProgressCallback pausedProgressCallback;
    NativePlaybackCompletionCallback pausedCompletionCallback;
    NativePlaybackResult pausedResult;
    bool emitPausedStop = false;
    {
        std::lock_guard const lock(m_mutex);
        m_pendingPlayback.reset();
        if (m_isPaused && m_pausedPlayback)
        {
            pausedProgressCallback = m_pausedPlayback->progressCallback;
            pausedCompletionCallback = m_pausedPlayback->completionCallback;
            pausedResult.backend = m_activeBackend;
            pausedResult.layout = m_activeLayout;
            pausedResult.sessionKind = m_activeSessionKind;
            pausedResult.comparisonRouteId = m_activeComparisonRouteId;
            pausedResult.sampleRate = static_cast<int64_t>(m_activeSampleRate);
            pausedResult.frameCount = m_activeDurationFrames;
            pausedResult.playbackPositionFrames = m_activePositionFrames;
            pausedResult.playbackPositionSeconds =
                NativePlaybackDetail::FramesToPlaybackSeconds(m_activePositionFrames, m_activeSampleRate);
            pausedResult.durationSeconds =
                NativePlaybackDetail::FramesToPlaybackSeconds(m_activeDurationFrames, m_activeSampleRate);
            pausedResult.stopped = true;
            m_pausedPlayback.reset();
            m_isPaused = false;
            m_isPlaying = false;
            m_isComparisonPlayback = false;
            m_activeProgressCallback = {};
            m_activeCompletionCallback = {};
            m_activeBackend.clear();
            m_activeLayout.clear();
            m_activeSessionKind = NativePlaybackSessionKindToken(
                NativePlaybackSessionKind::Artifact);
            m_activePositionFrames = 0;
            m_activeDurationFrames = 0;
            m_activeSampleRate = 0;
            emitPausedStop = true;
        }
        else if (m_activeStopRequested)
        {
            m_interruptAction = InterruptAction::Stop;
            m_activeStopRequested->store(true);
        }
    }

    if (emitPausedStop)
    {
        NativePlaybackDetail::EmitTransportProgress(
            pausedProgressCallback,
            "Playback Stopped",
            "Playback was stopped before the track reached the end.",
            "stopped",
            pausedResult.backend,
            pausedResult.layout,
            pausedResult.sessionKind,
            pausedResult.comparisonRouteId,
            pausedResult.playbackPositionFrames,
            pausedResult.frameCount,
            static_cast<uint32_t>(pausedResult.sampleRate));
        if (pausedCompletionCallback)
        {
            pausedCompletionCallback(pausedResult);
        }
    }
    m_conditionVariable.notify_all();
}

void NativePlaybackService::Pause()
{
    {
        std::lock_guard const lock(m_mutex);
        if (!m_isPlaying || m_isPaused || !m_activeStopRequested)
        {
            return;
        }

        m_pausedPlayback = std::make_unique<PendingPlayback>(PendingPlayback{
            .request = m_activeRequest,
            .progressCallback = m_activeProgressCallback,
            .completionCallback = m_activeCompletionCallback,
        });
        m_pausedPlayback->request.startFrame = NativePlaybackDetail::ClampPlaybackFrame(
            m_activePositionFrames,
            m_activeDurationFrames);
        m_pausedPlayback->request.comparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(m_activeComparisonRouteId);
        m_interruptAction = InterruptAction::Pause;
        m_activeStopRequested->store(true);
    }

    m_conditionVariable.notify_all();
}

void NativePlaybackService::Resume()
{
    {
        std::lock_guard const lock(m_mutex);
        if (!m_isPaused || !m_pausedPlayback)
        {
            return;
        }

        m_pendingPlayback = std::move(m_pausedPlayback);
        m_pendingPlayback->request.comparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(m_activeComparisonRouteId);
        m_isPaused = false;
    }

    m_conditionVariable.notify_all();
}

void NativePlaybackService::SeekToSeconds(double positionSeconds)
{
    NativePlaybackProgressCallback pausedProgressCallback;
    NativePlaybackProgress pausedProgress;
    {
        std::lock_guard const lock(m_mutex);
        if (m_activeSampleRate == 0 || m_activeDurationFrames <= 0)
        {
            return;
        }

        auto const targetFrame = NativePlaybackDetail::SecondsToPlaybackFrame(
            positionSeconds,
            m_activeSampleRate,
            m_activeDurationFrames);

        if (m_isPaused && m_pausedPlayback)
        {
            m_pausedPlayback->request.startFrame = targetFrame;
            m_pausedPlayback->request.comparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(m_activeComparisonRouteId);
            m_activePositionFrames = targetFrame;
            pausedProgressCallback = m_pausedPlayback->progressCallback;
            pausedProgress = NativePlaybackDetail::MakeTransportProgress(
                "Playback Paused",
                "Playback is paused at the requested position.",
                "paused",
                m_activeBackend,
                m_activeLayout,
                m_activeSessionKind,
                m_activeComparisonRouteId,
                targetFrame,
                m_activeDurationFrames,
                m_activeSampleRate);
        }
        else if (m_isPlaying && m_activeStopRequested)
        {
            m_pendingPlayback = std::make_unique<PendingPlayback>(PendingPlayback{
                .request = m_activeRequest,
                .progressCallback = m_activeProgressCallback,
                .completionCallback = m_activeCompletionCallback,
            });
            m_pendingPlayback->request.startFrame = targetFrame;
            m_pendingPlayback->request.comparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(m_activeComparisonRouteId);
            m_interruptAction = InterruptAction::Replace;
            m_activeStopRequested->store(true);
        }
        else
        {
            return;
        }
    }

    if (pausedProgressCallback)
    {
        pausedProgressCallback(pausedProgress);
    }

    m_conditionVariable.notify_all();
}

void NativePlaybackService::SetComparisonRoute(std::string routeId)
{
    std::lock_guard const lock(m_mutex);
    if (!m_isComparisonPlayback)
    {
        return;
    }

    m_activeComparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(std::move(routeId));
    if (m_pausedPlayback)
    {
        m_pausedPlayback->request.comparisonRouteId = m_activeComparisonRouteId;
    }
}

void NativePlaybackService::SwapComparisonSides()
{
    std::lock_guard const lock(m_mutex);
    if (!m_isComparisonPlayback)
    {
        return;
    }

    m_activeComparisonRouteId = NativePlaybackDetail::ToComparisonRouteId(
        NativePlaybackDetail::SwapComparisonRoute(
            NativePlaybackDetail::ParseComparisonRouteId(m_activeComparisonRouteId)));
    if (m_pausedPlayback)
    {
        m_pausedPlayback->request.comparisonRouteId = m_activeComparisonRouteId;
    }
}

void NativePlaybackService::SetVolume(double volume)
{
    if (!std::isfinite(volume))
    {
        volume = 1.0;
    }

    m_outputVolume.store(std::clamp(volume, 0.0, 1.0));
}

void NativePlaybackService::SetComparisonChannelVolumes(double leftVolume, double rightVolume)
{
    if (!std::isfinite(leftVolume))
    {
        leftVolume = 1.0;
    }
    if (!std::isfinite(rightVolume))
    {
        rightVolume = 1.0;
    }

    m_comparisonLeftVolume.store(std::clamp(leftVolume, 0.0, 2.0));
    m_comparisonRightVolume.store(std::clamp(rightVolume, 0.0, 2.0));
}

double NativePlaybackService::Volume() const
{
    return m_outputVolume.load();
}

bool NativePlaybackService::IsPlaying() const
{
    std::lock_guard const lock(m_mutex);
    return m_isPlaying;
}

bool NativePlaybackService::IsPaused() const
{
    std::lock_guard const lock(m_mutex);
    return m_isPaused;
}

bool NativePlaybackService::IsComparisonPlaybackActive() const
{
    std::lock_guard const lock(m_mutex);
    return m_isComparisonPlayback;
}

void NativePlaybackService::WorkerMain()
{
    for (;;)
    {
        std::unique_ptr<PendingPlayback> playback;
        auto stopRequested = std::make_shared<std::atomic_bool>(false);

        {
            std::unique_lock lock(m_mutex);
            m_conditionVariable.wait(lock, [this]()
                                     { return m_shutdownRequested || m_pendingPlayback != nullptr; });

            if (m_shutdownRequested)
            {
                break;
            }

            playback = std::move(m_pendingPlayback);
            m_activeStopRequested = stopRequested;
            m_activeRequest = playback->request;
            m_activeProgressCallback = playback->progressCallback;
            m_activeCompletionCallback = playback->completionCallback;
            m_activeComparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(playback->request.comparisonRouteId);
            m_activeBackend.clear();
            m_activeLayout.clear();
            m_activePositionFrames = playback->request.startFrame;
            m_activeDurationFrames = 0;
            m_activeSampleRate = 0;
            m_isComparisonPlayback =
                !playback->request.comparisonSourceAudioPath.empty() &&
                !playback->request.comparisonBinauralAudioPath.empty();
            m_activeSessionKind = NativePlaybackSessionKindToken(
                m_isComparisonPlayback
                    ? NativePlaybackSessionKind::SourceBinauralCompare
                    : NativePlaybackSessionKind::Artifact);
            m_isPlaying = true;
            m_isPaused = false;
        }

        try
        {
            auto const progressCallback = [this, callback = playback->progressCallback](NativePlaybackProgress const& progress)
            {
                auto shouldForward = true;
                {
                    std::lock_guard const lock(m_mutex);
                    if (progress.headline == "Playback Stopped" &&
                        m_interruptAction != InterruptAction::Stop)
                    {
                        shouldForward = false;
                    }

                    if (!progress.backend.empty())
                    {
                        m_activeBackend = progress.backend;
                    }
                    if (!progress.layout.empty())
                    {
                        m_activeLayout = progress.layout;
                    }
                    if (!progress.sessionKind.empty())
                    {
                        m_activeSessionKind = progress.sessionKind;
                    }
                    if (!progress.comparisonRouteId.empty())
                    {
                        m_activeComparisonRouteId = NativePlaybackDetail::NormalizeComparisonRouteId(progress.comparisonRouteId);
                    }
                    if (progress.sampleRate != 0)
                    {
                        m_activeSampleRate = progress.sampleRate;
                    }
                    if (progress.durationFrames > 0)
                    {
                        m_activeDurationFrames = progress.durationFrames;
                    }
                    m_activePositionFrames = progress.positionFrames;
                }

                if (shouldForward && callback)
                {
                    callback(progress);
                }
            };

            auto const result = NativePlaybackDetail::ActiveNativePlaybackRunner()(
                playback->request,
                *stopRequested,
                progressCallback,
                [this]()
                {
                    std::lock_guard const lock(m_mutex);
                    return m_activeComparisonRouteId;
                },
                [this]()
                {
                    return m_outputVolume.load();
                },
                [this]()
                {
                    return std::pair<double, double>{
                        m_comparisonLeftVolume.load(),
                        m_comparisonRightVolume.load(),
                    };
                });

            InterruptAction action = InterruptAction::None;
            std::string finalComparisonRouteId;
            {
                std::lock_guard const lock(m_mutex);
                if (m_activeStopRequested == stopRequested)
                {
                    m_activeStopRequested.reset();
                }
                action = m_interruptAction;
                m_interruptAction = InterruptAction::None;

                m_activeBackend = result.backend;
                m_activeLayout = result.layout;
                m_activeSessionKind = result.sessionKind;
                m_activePositionFrames = result.playbackPositionFrames;
                m_activeDurationFrames = result.frameCount;
                m_activeSampleRate = static_cast<uint32_t>(result.sampleRate);
                finalComparisonRouteId = m_activeComparisonRouteId;

                if (action == InterruptAction::Pause)
                {
                    m_isPaused = true;
                }
                else if (action != InterruptAction::Replace)
                {
                    m_isComparisonPlayback = false;
                    m_isPlaying = false;
                    m_isPaused = false;
                }
            }

            if (action == InterruptAction::Pause)
            {
                NativePlaybackDetail::EmitTransportProgress(
                    playback->progressCallback,
                    "Playback Paused",
                    "Playback is paused. Resume or seek from the player controls.",
                    "paused",
                    result.backend,
                    result.layout,
                    result.sessionKind,
                    finalComparisonRouteId,
                    result.playbackPositionFrames,
                    result.frameCount,
                    static_cast<uint32_t>(result.sampleRate));
                continue;
            }

            if (action == InterruptAction::Replace)
            {
                continue;
            }

            if (playback->completionCallback)
            {
                playback->completionCallback(result);
            }
        }
        catch (std::exception const& error)
        {
            std::string failedBackend;
            std::string failedLayout;
            std::string failedSessionKind;
            std::string failedComparisonRouteId;
            int64_t failedPositionFrames = 0;
            int64_t failedDurationFrames = 0;
            uint32_t failedSampleRate = 0;
            {
                std::lock_guard const lock(m_mutex);
                if (m_activeStopRequested == stopRequested)
                {
                    m_activeStopRequested.reset();
                }

                failedBackend = m_activeBackend;
                failedLayout = m_activeLayout;
                failedSessionKind = m_activeSessionKind;
                failedComparisonRouteId = m_activeComparisonRouteId;
                failedPositionFrames = m_activePositionFrames;
                failedDurationFrames = m_activeDurationFrames;
                failedSampleRate = m_activeSampleRate;

                m_interruptAction = InterruptAction::None;
                m_isComparisonPlayback = false;
                m_isPlaying = false;
                m_isPaused = false;
            }
            ::Stereo2Spatial::LogDiagnosticsException(
                L"native_playback.worker",
                L"Native playback worker failed.",
                error);
            NativePlaybackDetail::EmitTransportProgress(
                playback->progressCallback,
                "Playback Failed",
                error.what(),
                std::string(NativePlaybackTransportStateToken(
                    NativePlaybackTransportState::Failed)),
                std::move(failedBackend),
                std::move(failedLayout),
                std::move(failedSessionKind),
                std::move(failedComparisonRouteId),
                failedPositionFrames,
                failedDurationFrames,
                failedSampleRate,
                "error");
        }
    }
}
} // namespace Stereo2Spatial
