#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogCollectionPresenter.h"
#include "Shell/Library/ShellLibraryTracksPaneHost.h"

#include <algorithm>
#include <filesystem>
#include <optional>

namespace
{
namespace fs = std::filesystem;

::Stereo2Spatial::ShellPlaybackTrack BuildPlaybackTrack(
    ::Stereo2Spatial::LibraryTrackSnapshot const& track)
{
    return ::Stereo2Spatial::ShellPlaybackTrack{
        .trackId = track.trackId,
        .title = track.title,
        .sourcePath = fs::path(track.pathText),
        .spatialPath = fs::path(track.spatialPath),
        .binauralPath = fs::path(track.binauralPath),
        .canPlaySource = !track.pathText.empty(),
        .canPlaySpatial = track.hasSpatial && !track.spatialPath.empty(),
        .canPlayBinaural = track.hasBinaural && !track.binauralPath.empty(),
        .canPlayComparison = !track.pathText.empty() && track.hasBinaural && !track.binauralPath.empty(),
    };
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
std::optional<::Stereo2Spatial::ShellPlaybackTrack> ShellView::ResolveProjectedPlaybackTrack(int64_t const trackId) const
{
    auto const& tracks = m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks;
    auto const iterator = std::find_if(
        tracks.begin(),
        tracks.end(),
        [trackId](::Stereo2Spatial::LibraryTrackSnapshot const& track)
        {
            return track.trackId == trackId;
        });
    if (iterator == tracks.end())
    {
        return std::nullopt;
    }

    return BuildPlaybackTrack(*iterator);
}

std::optional<size_t> ShellView::FindProjectedPlaybackTrackIndex(int64_t const trackId) const
{
    auto const& tracks = m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks;
    for (size_t index = 0; index < tracks.size(); ++index)
    {
        if (tracks[index].trackId == trackId)
        {
            return index;
        }
    }

    return std::nullopt;
}

std::optional<int64_t> ShellView::ProjectedPlaybackTrackIdAt(size_t const index) const
{
    auto const& tracks = m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks;
    if (index >= tracks.size())
    {
        return std::nullopt;
    }

    return tracks[index].trackId;
}
} // namespace winrt::Stereo2Spatial::implementation
