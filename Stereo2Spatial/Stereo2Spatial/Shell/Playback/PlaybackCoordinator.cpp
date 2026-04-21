#include "Shell/Playback/PlaybackCoordinator.h"

#include "Runtime/NativePlaybackRequestContract.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <iomanip>
#include <sstream>

namespace
{
using Stereo2Spatial::NativePlaybackProgress;
using Stereo2Spatial::NativePlaybackRequest;
using Stereo2Spatial::NativePlaybackResult;
using Stereo2Spatial::ShellLibraryPlaybackMode;
using Stereo2Spatial::ShellPlaybackCoordinator;
using Stereo2Spatial::ShellPlaybackDriver;
using Stereo2Spatial::ShellPlaybackStartDecision;
using Stereo2Spatial::ShellPlaybackTrack;

constexpr std::wstring_view kSourceLeftBinauralRight = L"source_left_binaural_right";
constexpr std::wstring_view kBinauralLeftSourceRight = L"binaural_left_source_right";

double ClampPlaybackPercent(double const value) noexcept
{
    return std::clamp(value, 0.0, 100.0);
}

std::wstring ToWideString(std::string const& value)
{
    return std::wstring(value.begin(), value.end());
}

std::string ToRouteToken(std::wstring_view const routeId)
{
    return ShellPlaybackCoordinator::NormalizeComparisonRouteId(routeId) == kBinauralLeftSourceRight
               ? "binaural_left_source_right"
               : "source_left_binaural_right";
}

std::wstring BuildBackendSummary(
    std::string const& backend,
    std::string const& layout)
{
    if (backend.empty() && layout.empty())
    {
        return {};
    }

    std::wstring summary;
    if (!backend.empty())
    {
        summary = L"Backend: " + ToWideString(backend);
    }

    if (!layout.empty())
    {
        if (!summary.empty())
        {
            summary += L" | ";
        }

        summary += L"Layout: " + ToWideString(layout);
    }

    return summary;
}

std::wstring FormatPlaybackClock(double const seconds)
{
    auto const clampedSeconds = std::max(0.0, seconds);
    auto const totalSeconds = static_cast<int64_t>(std::llround(clampedSeconds));
    auto const hours = totalSeconds / 3600;
    auto const minutes = (totalSeconds % 3600) / 60;
    auto const remainingSeconds = totalSeconds % 60;

    std::wstringstream stream;
    stream.fill(L'0');
    if (hours > 0)
    {
        stream << hours << L":" << std::setw(2) << minutes << L":" << std::setw(2) << remainingSeconds;
    }
    else
    {
        stream << minutes << L":" << std::setw(2) << remainingSeconds;
    }

    return stream.str();
}
} // namespace

namespace Stereo2Spatial
{
ShellPlaybackState const& ShellPlaybackCoordinator::State() const noexcept
{
    return m_state;
}

void ShellPlaybackCoordinator::RestorePersistedVolumes(
    double const playbackVolumePercent,
    double const comparisonLeftVolumePercent,
    double const comparisonRightVolumePercent) noexcept
{
    m_state.volumePercent = ClampPlaybackPercent(playbackVolumePercent);
    m_state.comparisonLeftVolumePercent = ClampPlaybackPercent(comparisonLeftVolumePercent);
    m_state.comparisonRightVolumePercent = ClampPlaybackPercent(comparisonRightVolumePercent);
}

void ShellPlaybackCoordinator::SetStatusSummary(std::wstring_view const summary)
{
    m_state.statusSummary = std::wstring(summary);
}

bool ShellPlaybackCoordinator::SetPlaybackVolumePercent(double const value) noexcept
{
    auto const clampedValue = ClampPlaybackPercent(value);
    if (std::abs(clampedValue - m_state.volumePercent) < 0.05)
    {
        return false;
    }

    m_state.volumePercent = clampedValue;
    return true;
}

bool ShellPlaybackCoordinator::SetComparisonLeftVolumePercent(double const value) noexcept
{
    auto const clampedValue = ClampPlaybackPercent(value);
    if (std::abs(clampedValue - m_state.comparisonLeftVolumePercent) < 0.05)
    {
        return false;
    }

    m_state.comparisonLeftVolumePercent = clampedValue;
    return true;
}

bool ShellPlaybackCoordinator::SetComparisonRightVolumePercent(double const value) noexcept
{
    auto const clampedValue = ClampPlaybackPercent(value);
    if (std::abs(clampedValue - m_state.comparisonRightVolumePercent) < 0.05)
    {
        return false;
    }

    m_state.comparisonRightVolumePercent = clampedValue;
    return true;
}

bool ShellPlaybackCoordinator::QueueSeek(double const requestedSeconds) noexcept
{
    if (!m_state.CanSeek())
    {
        return false;
    }

    if (std::abs(requestedSeconds - m_state.positionSeconds) < 0.05 && !m_state.seekPending)
    {
        return false;
    }

    m_state.pendingSeekSeconds = requestedSeconds;
    m_state.seekPending = true;
    return true;
}

std::optional<double> ShellPlaybackCoordinator::BeginPendingSeek() noexcept
{
    if (!m_state.seekPending || !m_state.CanSeek())
    {
        return std::nullopt;
    }

    auto const targetSeconds = m_state.pendingSeekSeconds;
    m_state.seekPending = false;
    m_state.statusSummary = L"Seeking...";
    return targetSeconds;
}

void ShellPlaybackCoordinator::ApplyImmediateSeekPosition(double const requestedSeconds) noexcept
{
    m_state.pendingSeekSeconds = requestedSeconds;
    m_state.seekPending = false;
    m_state.positionSeconds = requestedSeconds;
}

void ShellPlaybackCoordinator::SetStopping() noexcept
{
    m_state.seekPending = false;
    m_state.statusSummary = L"Stopping playback...";
}

void ShellPlaybackCoordinator::ApplySimulatedPause() noexcept
{
    m_state.transportState = L"paused";
    m_state.canPause = false;
    m_state.canResume = true;
    m_state.statusSummary = L"Paused.";
}

void ShellPlaybackCoordinator::ApplySimulatedResume() noexcept
{
    m_state.transportState = L"playing";
    m_state.canPause = true;
    m_state.canResume = false;
    m_state.statusSummary =
        m_state.comparisonActive
            ? L"Playing compare."
            : L"Playing.";
}

NativePlaybackResult ShellPlaybackCoordinator::BuildSimulatedStopResult() const
{
    NativePlaybackResult result;
    result.stopped = true;
    result.durationSeconds = std::max(m_state.durationSeconds, 0.0);
    result.playbackPositionSeconds = std::clamp(
        m_state.positionSeconds,
        0.0,
        result.durationSeconds);
    result.comparisonRouteId = ToRouteToken(m_state.comparisonRouteId);
    return result;
}

bool ShellPlaybackCoordinator::SwapComparisonRoute() noexcept
{
    auto const swappedRoute = SwapComparisonRouteId(m_state.comparisonRouteId);
    if (swappedRoute == m_state.comparisonRouteId)
    {
        return false;
    }

    m_state.comparisonRouteId = swappedRoute;
    return true;
}

ShellPlaybackStartDecision ShellPlaybackCoordinator::BeginTrackPlayback(
    ShellPlaybackTrack const& track,
    ShellLibraryPlaybackMode const mode,
    bool const simulatePlayback)
{
    if (track.trackId == 0)
    {
        return ShellPlaybackStartDecision{
            .failureSummary = L"Select a library track before starting playback.",
        };
    }

    NativePlaybackRequest request;
    request.preferredBackend = "auto";
    request.startFrame = 0;

    std::wstring playbackKind;
    switch (mode)
    {
    case ShellLibraryPlaybackMode::Source:
        if (!track.canPlaySource)
        {
            return ShellPlaybackStartDecision{
                .failureSummary = L"The selected track does not have a playable source file.",
            };
        }
        request.audioPath = track.sourcePath;
        request.targetSampleRate = 48000;
        playbackKind = L"source";
        break;
    case ShellLibraryPlaybackMode::Spatial:
        if (!track.canPlaySpatial)
        {
            return ShellPlaybackStartDecision{
                .failureSummary = L"The selected track does not have a spatial output yet.",
            };
        }
        request.audioPath = track.spatialPath;
        playbackKind = L"spatial";
        break;
    case ShellLibraryPlaybackMode::Binaural:
        if (!track.canPlayBinaural)
        {
            return ShellPlaybackStartDecision{
                .failureSummary = L"The selected track does not have a binaural output yet.",
            };
        }
        request.audioPath = track.binauralPath;
        playbackKind = L"binaural";
        break;
    case ShellLibraryPlaybackMode::Comparison:
        if (!track.canPlayComparison)
        {
            return ShellPlaybackStartDecision{
                .failureSummary = L"The selected track needs a binaural output before compare playback can start.",
            };
        }
        request.comparisonSourceAudioPath = track.sourcePath;
        request.comparisonBinauralAudioPath = track.binauralPath;
        request.comparisonRouteId = ToRouteToken(m_state.comparisonRouteId);
        playbackKind = L"comparison";
        break;
    }

    m_state.busy = true;
    m_state.comparisonActive = mode == ShellLibraryPlaybackMode::Comparison;
    m_state.nowPlayingTrackId = track.trackId;
    m_state.nowPlayingTitle = track.title;
    m_state.nowPlayingKind = playbackKind;
    m_state.transportState = L"starting";
    m_state.positionSeconds = 0.0;
    m_state.durationSeconds = 0.0;
    m_state.canPause = false;
    m_state.canResume = false;
    m_state.canSeek = false;
    m_state.seekPending = false;
    m_state.pendingSeekSeconds = 0.0;
    m_state.statusSummary = L"Loading '" + m_state.nowPlayingTitle + L"'...";
    m_state.backendSummary.clear();
    m_state.activeDriver =
        mode == ShellLibraryPlaybackMode::Source || mode == ShellLibraryPlaybackMode::Binaural
            ? ShellPlaybackDriver::WindowsMedia
            : ShellPlaybackDriver::Native;

    if (simulatePlayback)
    {
        m_state.transportState = L"playing";
        m_state.durationSeconds = std::max(m_state.durationSeconds, 10.0);
        m_state.canPause = true;
        m_state.canResume = false;
        m_state.canSeek = true;
        m_state.statusSummary =
            mode == ShellLibraryPlaybackMode::Comparison
                ? L"Playing compare."
                : L"Playing.";
        m_state.backendSummary = L"Simulated playback for packaged UI automation.";
    }

    return ShellPlaybackStartDecision{
        .accepted = true,
        .actionSummary =
            std::wstring(L"Starting ") + PlaybackKindSummary(playbackKind) +
            L" playback for '" + m_state.nowPlayingTitle + L"'.",
        .driver = m_state.activeDriver,
        .request = std::move(request),
    };
}

void ShellPlaybackCoordinator::ApplyProgress(NativePlaybackProgress const& progress) noexcept
{
    if (!progress.transportState.empty())
    {
        m_state.transportState = ToWideString(progress.transportState);
        if (!progress.sessionKind.empty())
        {
            m_state.comparisonActive =
                IsComparisonNativePlaybackSessionKind(progress.sessionKind);
        }
        m_state.positionSeconds = progress.positionSeconds;
        m_state.durationSeconds = progress.durationSeconds;
        m_state.canPause = progress.canPause;
        m_state.canResume = progress.canResume;
        m_state.canSeek = progress.canSeek;
        if (!progress.comparisonRouteId.empty())
        {
            m_state.comparisonRouteId = NormalizeComparisonRouteId(ToWideString(progress.comparisonRouteId));
        }
        m_state.backendSummary = BuildBackendSummary(progress.backend, progress.layout);
        auto const transportState =
            TryParseNativePlaybackTransportState(progress.transportState);
        m_state.busy =
            transportState.has_value() &&
            IsActiveNativePlaybackTransportState(*transportState);
    }

    m_state.statusSummary = PlaybackProgressSummary(progress);

    if (IsFailedNativePlaybackProgress(progress))
    {
        m_state.busy = false;
        m_state.comparisonActive = false;
        m_state.activeDriver = ShellPlaybackDriver::None;
        m_state.transportState = L"failed";
        m_state.canPause = false;
        m_state.canResume = false;
        m_state.canSeek = false;
        m_state.seekPending = false;
        m_state.backendSummary.clear();
    }
    else if (progress.headline == "Playback Completed")
    {
        m_state.backendSummary.clear();
    }
}

void ShellPlaybackCoordinator::ApplyCompletion(NativePlaybackResult const& result) noexcept
{
    m_state.busy = false;
    m_state.comparisonActive = false;
    m_state.activeDriver = ShellPlaybackDriver::None;
    m_state.transportState = result.stopped ? L"stopped" : L"completed";
    m_state.positionSeconds = result.playbackPositionSeconds;
    m_state.durationSeconds = std::max(result.durationSeconds, result.playbackPositionSeconds);
    m_state.canPause = false;
    m_state.canResume = false;
    m_state.canSeek = false;
    m_state.seekPending = false;

    if (!result.comparisonRouteId.empty())
    {
        m_state.comparisonRouteId = NormalizeComparisonRouteId(ToWideString(result.comparisonRouteId));
    }

    m_state.backendSummary.clear();
    m_state.statusSummary = result.stopped
                                ? std::wstring{L"Playback stopped."}
                                : std::wstring{L"Select a track in the library to start playback."};
}

std::wstring ShellPlaybackCoordinator::PlaybackSessionSummary(
    std::wstring_view const selectedTrackTitle) const
{
    if (m_state.busy && !m_state.nowPlayingTitle.empty())
    {
        return std::wstring(L"Now playing '") + m_state.nowPlayingTitle + L"' as " +
               PlaybackKindSummary(m_state.nowPlayingKind) + L".";
    }

    if (!selectedTrackTitle.empty())
    {
        return std::wstring(L"Selected '") + std::wstring(selectedTrackTitle) + L"'.";
    }

    return L"Select a track in the library to start playback.";
}

std::wstring ShellPlaybackCoordinator::PlaybackRouteSummary(bool const comparisonAvailable) const
{
    if (!(m_state.comparisonActive || comparisonAvailable))
    {
        return L"Compare unavailable.";
    }

    return PlaybackComparisonRouteSummary(m_state.comparisonRouteId);
}

std::wstring ShellPlaybackCoordinator::PlaybackTransportSummary() const
{
    auto const positionSeconds = m_state.SeekPositionSeconds();
    auto const durationSeconds = std::max(m_state.durationSeconds, positionSeconds);
    auto stateLabel = m_state.transportState;
    if (stateLabel.empty() || stateLabel == L"idle")
    {
        stateLabel = L"Idle";
    }
    else
    {
        stateLabel[0] = static_cast<wchar_t>(std::towupper(stateLabel[0]));
    }

    return FormatPlaybackClock(positionSeconds) + L" / " + FormatPlaybackClock(durationSeconds) +
           L"  |  " + stateLabel;
}

std::wstring ShellPlaybackCoordinator::NormalizeComparisonRouteId(std::wstring_view const routeId)
{
    return routeId == kBinauralLeftSourceRight
               ? std::wstring{routeId}
               : std::wstring{kSourceLeftBinauralRight};
}

std::wstring ShellPlaybackCoordinator::SwapComparisonRouteId(std::wstring_view const routeId)
{
    return NormalizeComparisonRouteId(routeId) == kBinauralLeftSourceRight
               ? std::wstring{kSourceLeftBinauralRight}
               : std::wstring{kBinauralLeftSourceRight};
}

std::wstring ShellPlaybackCoordinator::PlaybackComparisonRouteSummary(std::wstring_view const routeId)
{
    return NormalizeComparisonRouteId(routeId) == kBinauralLeftSourceRight
               ? L"Compare route: left ear = binaural left, right ear = source right."
               : L"Compare route: left ear = source left, right ear = binaural right.";
}

std::wstring ShellPlaybackCoordinator::PlaybackKindSummary(std::wstring_view const playbackKind)
{
    if (playbackKind == L"spatial")
    {
        return L"spatial output";
    }
    if (playbackKind == L"binaural")
    {
        return L"binaural output";
    }
    if (playbackKind == L"comparison")
    {
        return L"live compare session";
    }
    return L"source track";
}

std::wstring ShellPlaybackCoordinator::PlaybackProgressSummary(
    NativePlaybackProgress const& progress)
{
    std::wstring const headline = ToWideString(progress.headline);
    auto const compareSession =
        IsComparisonNativePlaybackSessionKind(progress.sessionKind);
    auto const transportState =
        TryParseNativePlaybackTransportState(progress.transportState);

    if (IsFailedNativePlaybackProgress(progress))
    {
        return L"Couldn't play this track.";
    }
    if (headline == L"Loading Comparison Session")
    {
        return L"Loading compare...";
    }
    if (headline == L"Loading Playback Source")
    {
        return L"Loading audio...";
    }
    if (headline == L"Starting Playback")
    {
        return L"Starting playback...";
    }
    if (headline == L"Rebuilding WASAPI Stream")
    {
        return L"Reconnecting audio...";
    }
    if (headline == L"Playback Paused" ||
        (transportState.has_value() &&
         *transportState == NativePlaybackTransportState::Paused))
    {
        return L"Paused.";
    }
    if (headline == L"Playback Stopped" ||
        (transportState.has_value() &&
         *transportState == NativePlaybackTransportState::Stopped))
    {
        return L"Playback stopped.";
    }
    if (transportState.has_value() &&
        *transportState == NativePlaybackTransportState::Seeking)
    {
        return L"Seeking...";
    }
    if (transportState.has_value() &&
        *transportState == NativePlaybackTransportState::Playing)
    {
        return compareSession ? L"Playing compare." : L"Playing.";
    }

    return L"Starting playback...";
}

std::wstring ShellPlaybackCoordinator::FormatPlaybackVolumeSummary(double const percent)
{
    auto const clampedPercent = ClampPlaybackPercent(percent);
    return std::to_wstring(static_cast<int32_t>(std::llround(clampedPercent))) + L"%";
}

ShellLibraryPlaybackMode ShellPlaybackCoordinator::ResolveContinuationMode(
    std::wstring_view const playbackKind,
    bool const canPlaySpatial,
    bool const canPlayBinaural,
    bool const canPlayComparison) noexcept
{
    if (playbackKind == L"spatial" && canPlaySpatial)
    {
        return ShellLibraryPlaybackMode::Spatial;
    }
    if (playbackKind == L"binaural" && canPlayBinaural)
    {
        return ShellLibraryPlaybackMode::Binaural;
    }
    if (playbackKind == L"comparison" && canPlayComparison)
    {
        return ShellLibraryPlaybackMode::Comparison;
    }

    return ShellLibraryPlaybackMode::Source;
}
} // namespace Stereo2Spatial
