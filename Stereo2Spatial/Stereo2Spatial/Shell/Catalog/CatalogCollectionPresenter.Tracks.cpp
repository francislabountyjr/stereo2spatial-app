#include "pch.h"
#include "Shell/Catalog/CatalogCollectionPresenter.h"

#include "Shell/Catalog/CatalogCollectionPresenter.Internal.h"
#include "Shell/Catalog/CatalogViewport.h"

#include <limits>

using namespace winrt;
using namespace Windows::Foundation;
using namespace ::Stereo2Spatial::Detail::ShellCatalogCollectionPresenter;

namespace
{
winrt::Stereo2Spatial::LibraryTrackItem MakeLibraryTrackItem(
    ::Stereo2Spatial::LibraryTrackSnapshot const& track)
{
    return make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
        track.trackId,
        hstring{track.title},
        hstring{track.browseSummary},
        hstring{track.summary},
        hstring{track.status},
        hstring{track.badgeText},
        hstring{track.pathText},
        hstring{track.spatialPath},
        hstring{track.binauralPath},
        hstring{track.queueActionLabel},
        hstring{track.artist},
        hstring{track.albumTitle},
        track.hasSpatial,
        track.hasBinaural,
        track.canQueueGeneration);
}

bool MatchesImmutableLibraryTrackSnapshot(
    winrt::Stereo2Spatial::LibraryTrackItem const& trackItem,
    ::Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
{
    return trackItem &&
           trackItem.TrackId() == snapshot.trackId &&
           trackItem.Title() == snapshot.title &&
           trackItem.BrowseSummary() == snapshot.browseSummary &&
           trackItem.PathText() == snapshot.pathText &&
           trackItem.Artist() == snapshot.artist &&
           trackItem.AlbumTitle() == snapshot.albumTitle;
}

bool MatchesMutableLibraryTrackSnapshot(
    winrt::Stereo2Spatial::LibraryTrackItem const& trackItem,
    ::Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
{
    return trackItem &&
           trackItem.Summary() == snapshot.summary &&
           trackItem.Status() == snapshot.status &&
           trackItem.BadgeText() == snapshot.badgeText &&
           trackItem.SpatialPath() == snapshot.spatialPath &&
           trackItem.BinauralPath() == snapshot.binauralPath &&
           trackItem.QueueActionLabel() == snapshot.queueActionLabel &&
           trackItem.HasSpatial() == snapshot.hasSpatial &&
           trackItem.HasBinaural() == snapshot.hasBinaural &&
           trackItem.CanQueueGeneration() == snapshot.canQueueGeneration;
}

bool ApplyLibraryTrackSnapshotCore(
    ::Stereo2Spatial::ShellCatalogCollectionPresenterContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem const& trackItem,
    ::Stereo2Spatial::LibraryTrackSnapshot const& snapshot,
    bool const notifyTrackUpdate)
{
    if (!trackItem)
    {
        return false;
    }

    if (MatchesMutableLibraryTrackSnapshot(trackItem, snapshot))
    {
        return false;
    }

    trackItem.Summary(hstring{snapshot.summary});
    trackItem.Status(hstring{snapshot.status});
    trackItem.BadgeText(hstring{snapshot.badgeText});
    trackItem.SpatialPath(hstring{snapshot.spatialPath});
    trackItem.BinauralPath(hstring{snapshot.binauralPath});
    trackItem.QueueActionLabel(hstring{snapshot.queueActionLabel});
    trackItem.HasSpatial(snapshot.hasSpatial);
    trackItem.HasBinaural(snapshot.hasBinaural);
    trackItem.CanQueueGeneration(snapshot.canQueueGeneration);

    if (!notifyTrackUpdate ||
        !context.notifyVisibleLibraryTrackUpdated)
    {
        return true;
    }

    context.notifyVisibleLibraryTrackUpdated(trackItem.TrackId());
    return true;
}
} // namespace

namespace Stereo2Spatial
{
void ReconcileLibraryTracksCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    uint32_t const initialVisibleCount)
{
    RequireVector(context.libraryTracks, "libraryTracks");
    RequireCallback(context.selectedLibraryTrackId, "selectedLibraryTrackId");
    RequireCallback(context.selectedLibraryTrackIds, "selectedLibraryTrackIds");
    RequireCallback(context.nowPlayingTrackId, "nowPlayingTrackId");

    auto const selectedLibraryTrackIds = context.selectedLibraryTrackIds();
    auto const desiredVisibleCount = ShellCatalogViewport::ResolveLibraryTrackVisibleCount(
        libraryTracks,
        context.state.visibleLibraryTrackCount,
        initialVisibleCount,
        context.selectedLibraryTrackId(),
        context.nowPlayingTrackId(),
        selectedLibraryTrackIds);
    context.state.visibleLibraryTrackCount = desiredVisibleCount;

    ReconcileObservableItems<winrt::Stereo2Spatial::LibraryTrackItem, int64_t>(
        context.libraryTracks,
        desiredVisibleCount,
        [&](uint32_t const index) -> auto const&
        {
            return libraryTracks[index];
        },
        [](winrt::Stereo2Spatial::LibraryTrackItem const& item, uint32_t const index)
        {
            return item
                       ? item.TrackId()
                       : std::numeric_limits<int64_t>::min() + static_cast<int64_t>(index);
        },
        [&](uint32_t const index)
        {
            return libraryTracks[index].trackId;
        },
        MakeLibraryTrackItem,
        [&](uint32_t const desiredIndex,
            winrt::Stereo2Spatial::LibraryTrackItem const& current,
            LibraryTrackSnapshot const& track)
        {
            if (!MatchesImmutableLibraryTrackSnapshot(current, track))
            {
                context.libraryTracks.SetAt(desiredIndex, MakeLibraryTrackItem(track));
                return;
            }

            (void)ApplyLibraryTrackSnapshotCore(context, current, track, false);
        });
}

winrt::Stereo2Spatial::LibraryTrackItem FindVisibleLibraryTrackItem(
    ShellCatalogCollectionPresenterContext const& context,
    int64_t const trackId)
{
    RequireVector(context.libraryTracks, "libraryTracks");

    for (auto const& item : context.libraryTracks)
    {
        if (item && item.TrackId() == trackId)
        {
            return item;
        }
    }

    return nullptr;
}

ShellVisibleLibraryTrackUpdateResult TryApplyVisibleLibraryTrackSnapshot(
    ShellCatalogCollectionPresenterContext const& context,
    int64_t const trackId,
    LibraryTrackSnapshot const& snapshot)
{
    auto const trackItem = FindVisibleLibraryTrackItem(context, trackId);
    if (!trackItem)
    {
        return ShellVisibleLibraryTrackUpdateResult::NotVisible;
    }

    if (!MatchesImmutableLibraryTrackSnapshot(trackItem, snapshot))
    {
        return ShellVisibleLibraryTrackUpdateResult::RequiresRefresh;
    }

    (void)ApplyLibraryTrackSnapshotCore(context, trackItem, snapshot, true);
    return ShellVisibleLibraryTrackUpdateResult::UpdatedInPlace;
}
} // namespace Stereo2Spatial
