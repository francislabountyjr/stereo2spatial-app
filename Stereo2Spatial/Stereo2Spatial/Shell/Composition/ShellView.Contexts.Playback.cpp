#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/Models/LibraryTrackItem.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellPlaybackPanePresentationContext ShellView::BuildPlaybackPanePresentationContext() const
{
    auto context = ::Stereo2Spatial::ShellPlaybackPanePresentationContext{
        .playbackPresentation = BuildPlaybackPresentationContext(),
    };

    if (auto const item = m_catalogDomainState.selectedLibraryTrack)
    {
        context.selectedLibraryTrackDetails = ::Stereo2Spatial::ShellSelectedLibraryTrackDetails{
            .title = std::wstring(item.Title()),
            .browseSummary = std::wstring(item.BrowseSummary()),
            .summary = std::wstring(item.Summary()),
            .pathText = std::wstring(item.PathText()),
            .badgeText = std::wstring(item.BadgeText()),
        };
    }

    return context;
}

::Stereo2Spatial::ShellPlaybackPresentationContext ShellView::BuildPlaybackPresentationContext() const
{
    auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{
        .playbackCoordinator = &m_playbackDomainState.playbackCoordinator,
        .projectedTracks = &m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks,
        .totalProjectedTrackCount = m_catalogDomainState.snapshotState.TotalProjectedLibraryTrackCount(
            !m_catalogDomainState.searchQuery.empty()),
        .selectedTrackId = m_catalogDomainState.selectedLibraryTrackId,
    };

    if (auto const item = m_catalogDomainState.selectedLibraryTrack)
    {
        context.selectedTrackFallback = ::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata{
            .trackId = item.TrackId(),
            .title = std::wstring(item.Title()),
            .artist = std::wstring(item.Artist()),
            .albumTitle = std::wstring(item.AlbumTitle()),
            .canPlaySource = item.CanPlaySource(),
            .canPlaySpatial = item.CanPlaySpatial(),
            .canPlayBinaural = item.CanPlayBinaural(),
            .canPlayComparison = item.CanPlayComparison(),
        };
    }

    return context;
}

void ShellView::RefreshPlaybackPanePresentationState()
{
    m_playbackDomainState.playbackPanePresentationState =
        ::Stereo2Spatial::BuildPlaybackPanePresentationState(
            BuildPlaybackPanePresentationContext());
}
} // namespace winrt::Stereo2Spatial::implementation
