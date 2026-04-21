#pragma once

#include "Shell/Library/LibrarySelectionCoordinator.h"
#include "Shell/Playback/PlaybackPresentation.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellPlaybackPanePresentationContext
{
    ShellPlaybackPresentationContext playbackPresentation;
    std::optional<ShellSelectedLibraryTrackDetails> selectedLibraryTrackDetails;
};

struct ShellPlaybackPanePresentationState
{
    std::wstring selectedLibraryTrackTitle;
    std::wstring selectedLibraryTrackSummary;
    std::wstring selectedLibraryTrackTechnicalSummary;
    std::wstring selectedLibraryTrackPath;
    std::wstring selectedLibraryTrackBadge;
    bool canPlayPreviousTrack = false;
    bool canPlayNextTrack = false;
    bool canSwapPlaybackComparisonRoute = false;
    bool canPausePlayback = false;
    bool canResumePlayback = false;
    bool canSeekPlayback = false;
    bool canStopPlayback = false;
    std::wstring playbackSessionSummary;
    std::wstring playbackStatusSummary;
    std::wstring playbackRouteSummary;
    bool comparisonPlaybackControlsVisible = false;
    double playbackSeekPositionSeconds = 0.0;
    double playbackSeekMaximumSeconds = 1.0;
    std::wstring playbackTransportSummary;
    double playbackVolumePercent = 100.0;
    std::wstring playbackVolumeSummary;
    double comparisonLeftVolumePercent = 100.0;
    std::wstring comparisonLeftVolumeSummary;
    double comparisonRightVolumePercent = 100.0;
    std::wstring comparisonRightVolumeSummary;
};

[[nodiscard]] ShellPlaybackPanePresentationState BuildPlaybackPanePresentationState(
    ShellPlaybackPanePresentationContext const& context);
[[nodiscard]] std::array<std::wstring_view, 25> const& PlaybackPanePropertyNames() noexcept;
} // namespace Stereo2Spatial
