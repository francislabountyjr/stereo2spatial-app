#include "pch.h"
#include "Shell/Playback/PlaybackPresentation.h"

namespace
{
::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata BuildTrackMetadata(
    ::Stereo2Spatial::LibraryTrackSnapshot const& track)
{
    return ::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata{
        .trackId = track.trackId,
        .title = track.title,
        .artist = track.artist,
        .albumTitle = track.albumTitle,
        .canPlaySource = !track.pathText.empty(),
        .canPlaySpatial = track.hasSpatial && !track.spatialPath.empty(),
        .canPlayBinaural = track.hasBinaural && !track.binauralPath.empty(),
        .canPlayComparison = !track.pathText.empty() && track.hasBinaural && !track.binauralPath.empty(),
    };
}

std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& ProjectedTracks(
    ::Stereo2Spatial::ShellPlaybackPresentationContext const& context)
{
    static std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const emptyTracks;
    return context.projectedTracks ? *context.projectedTracks : emptyTracks;
}

std::optional<::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata> ResolveSelectedTrackMetadata(
    ::Stereo2Spatial::ShellPlaybackPresentationContext const& context)
{
    if (context.selectedTrackId == 0)
    {
        return std::nullopt;
    }

    for (auto const& track : ProjectedTracks(context))
    {
        if (track.trackId == context.selectedTrackId)
        {
            return BuildTrackMetadata(track);
        }
    }

    if (context.selectedTrackFallback &&
        (context.selectedTrackFallback->trackId == 0 ||
         context.selectedTrackFallback->trackId == context.selectedTrackId))
    {
        return context.selectedTrackFallback;
    }

    return std::nullopt;
}

int64_t ResolveNavigationTrackId(
    ::Stereo2Spatial::ShellPlaybackPresentationContext const& context) noexcept
{
    if (context.playbackCoordinator == nullptr)
    {
        return context.selectedTrackId;
    }

    auto const& state = context.playbackCoordinator->State();
    return (state.busy && state.nowPlayingTrackId != 0)
               ? state.nowPlayingTrackId
               : context.selectedTrackId;
}

bool CanPlaySelectedTrackWithPredicate(
    ::Stereo2Spatial::ShellPlaybackPresentationContext const& context,
    bool ::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata::* predicate) noexcept
{
    auto const metadata = ResolveSelectedTrackMetadata(context);
    return metadata.has_value() && ((*metadata).*predicate);
}
} // namespace

namespace Stereo2Spatial
{
bool CanPlaySelectedPlaybackSource(
    ShellPlaybackPresentationContext const& context) noexcept
{
    return CanPlaySelectedTrackWithPredicate(
        context,
        &ShellPlaybackSelectedTrackMetadata::canPlaySource);
}

bool CanPlaySelectedPlaybackSpatial(
    ShellPlaybackPresentationContext const& context) noexcept
{
    return CanPlaySelectedTrackWithPredicate(
        context,
        &ShellPlaybackSelectedTrackMetadata::canPlaySpatial);
}

bool CanPlaySelectedPlaybackBinaural(
    ShellPlaybackPresentationContext const& context) noexcept
{
    return CanPlaySelectedTrackWithPredicate(
        context,
        &ShellPlaybackSelectedTrackMetadata::canPlayBinaural);
}

bool CanPlaySelectedPlaybackComparison(
    ShellPlaybackPresentationContext const& context) noexcept
{
    return CanPlaySelectedTrackWithPredicate(
        context,
        &ShellPlaybackSelectedTrackMetadata::canPlayComparison);
}

bool CanPlayAdjacentPlaybackTrack(
    ShellPlaybackPresentationContext const& context,
    int const direction) noexcept
{
    if (direction == 0)
    {
        return false;
    }

    auto const trackId = ResolveNavigationTrackId(context);
    auto const totalTrackCount = std::max(
        context.totalProjectedTrackCount,
        ProjectedTracks(context).size());
    if (trackId == 0 || totalTrackCount < 2)
    {
        return false;
    }

    auto const& tracks = ProjectedTracks(context);
    for (size_t index = 0; index < tracks.size(); ++index)
    {
        if (tracks[index].trackId != trackId)
        {
            continue;
        }

        if (direction < 0)
        {
            return index > 0;
        }

        return index + 1 < totalTrackCount;
    }

    return false;
}

std::wstring BuildPlaybackSessionSummary(
    ShellPlaybackPresentationContext const& context)
{
    if (context.playbackCoordinator == nullptr)
    {
        return L"Select a track in the library to start playback.";
    }

    auto const metadata = ResolveSelectedTrackMetadata(context);
    auto const selectedTitle = metadata
                                   ? std::wstring_view{metadata->title}
                                   : std::wstring_view{};
    return context.playbackCoordinator->PlaybackSessionSummary(selectedTitle);
}

std::wstring BuildPlaybackRouteSummary(
    ShellPlaybackPresentationContext const& context)
{
    if (context.playbackCoordinator == nullptr)
    {
        return L"Compare unavailable.";
    }

    return context.playbackCoordinator->PlaybackRouteSummary(
        CanPlaySelectedPlaybackComparison(context));
}

ShellSystemMediaUpdateRequest BuildPlaybackSystemMediaUpdateRequest(
    ShellPlaybackPresentationContext const& context)
{
    ShellSystemMediaUpdateRequest request;
    if (context.playbackCoordinator != nullptr)
    {
        request.playbackState = context.playbackCoordinator->State();
        request.seekPositionSeconds = context.playbackCoordinator->State().SeekPositionSeconds();
    }

    if (auto const metadata = ResolveSelectedTrackMetadata(context))
    {
        request.selectedTrack = ShellSystemMediaSelectedTrack{
            .title = metadata->title,
            .artist = metadata->artist,
            .albumTitle = metadata->albumTitle,
        };
        request.hasSelectedTrack = true;
    }

    request.canPlayNext = CanPlayAdjacentPlaybackTrack(context, 1);
    request.canPlayPrevious = CanPlayAdjacentPlaybackTrack(context, -1);
    return request;
}
} // namespace Stereo2Spatial
