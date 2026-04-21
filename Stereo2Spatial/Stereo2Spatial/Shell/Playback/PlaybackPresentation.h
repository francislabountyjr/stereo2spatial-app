#pragma once

#include "Data/LibraryStateDatabase.h"
#include "Shell/Playback/PlaybackCoordinator.h"
#include "Shell/Playback/SystemMedia/ShellSystemMediaCoordinator.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Stereo2Spatial
{
struct ShellPlaybackSelectedTrackMetadata
{
    int64_t trackId = 0;
    std::wstring title;
    std::wstring artist;
    std::wstring albumTitle;
    bool canPlaySource = false;
    bool canPlaySpatial = false;
    bool canPlayBinaural = false;
    bool canPlayComparison = false;
};

struct ShellPlaybackPresentationContext
{
    ShellPlaybackCoordinator const* playbackCoordinator = nullptr;
    std::vector<LibraryTrackSnapshot> const* projectedTracks = nullptr;
    size_t totalProjectedTrackCount = 0;
    int64_t selectedTrackId = 0;
    std::optional<ShellPlaybackSelectedTrackMetadata> selectedTrackFallback;
};

[[nodiscard]] bool CanPlaySelectedPlaybackSource(
    ShellPlaybackPresentationContext const& context) noexcept;
[[nodiscard]] bool CanPlaySelectedPlaybackSpatial(
    ShellPlaybackPresentationContext const& context) noexcept;
[[nodiscard]] bool CanPlaySelectedPlaybackBinaural(
    ShellPlaybackPresentationContext const& context) noexcept;
[[nodiscard]] bool CanPlaySelectedPlaybackComparison(
    ShellPlaybackPresentationContext const& context) noexcept;
[[nodiscard]] bool CanPlayAdjacentPlaybackTrack(
    ShellPlaybackPresentationContext const& context,
    int direction) noexcept;
[[nodiscard]] std::wstring BuildPlaybackSessionSummary(
    ShellPlaybackPresentationContext const& context);
[[nodiscard]] std::wstring BuildPlaybackRouteSummary(
    ShellPlaybackPresentationContext const& context);
[[nodiscard]] ShellSystemMediaUpdateRequest BuildPlaybackSystemMediaUpdateRequest(
    ShellPlaybackPresentationContext const& context);
} // namespace Stereo2Spatial
