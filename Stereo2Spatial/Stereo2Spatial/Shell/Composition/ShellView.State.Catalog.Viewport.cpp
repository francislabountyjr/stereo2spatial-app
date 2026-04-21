#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Catalog/CatalogViewport.h"
#include "Shell/Composition/ShellViewportUtilities.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::EnsureLibraryTrackVisibleCount(uint32_t const desiredCount)
{
    auto& snapshotState = m_catalogDomainState.snapshotState;
    if (desiredCount <= m_catalogDomainState.collectionPresenterState.visibleLibraryTrackCount)
    {
        return;
    }

    m_catalogDomainState.collectionPresenterState.visibleLibraryTrackCount = desiredCount;
    ::Stereo2Spatial::ExecuteRefreshProjectedLibraryTracksView(
        BuildCatalogProjectionCommandContext());
    if (!snapshotState.LatestSnapshot().libraryTracksFullyLoaded &&
        desiredCount > snapshotState.ProjectedSnapshot().libraryTracks.size())
    {
        auto operation =
            [lifetime = get_strong(), this, desiredCount]() -> fire_and_forget
        {
            co_await ::Stereo2Spatial::ExecuteEnsureLibraryTracksLoadedCommandAsync(
                BuildCatalogProjectionCommandContext(),
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(
                    m_catalogDomainState.projectionOperationState),
                desiredCount,
                kLibraryTrackPageIncrement);
        };
        operation();
    }
}

void ShellView::EnsureHistoryJobVisibleCount(uint32_t const desiredCount)
{
    auto& snapshotState = m_catalogDomainState.snapshotState;
    if (desiredCount <= m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount)
    {
        return;
    }

    m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount = desiredCount;
    ::Stereo2Spatial::ExecuteRefreshProjectedHistoryJobsView(
        BuildCatalogProjectionCommandContext());
    if (!snapshotState.LatestSnapshot().historyJobsFullyLoaded &&
        desiredCount > snapshotState.ProjectedSnapshot().historyJobs.size())
    {
        auto operation =
            [lifetime = get_strong(), this, desiredCount]() -> fire_and_forget
        {
            co_await ::Stereo2Spatial::ExecuteEnsureHistoryJobsLoadedCommandAsync(
                BuildCatalogProjectionCommandContext(),
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(
                    m_catalogDomainState.projectionOperationState),
                desiredCount,
                kHistoryJobPageIncrement);
        };
        operation();
    }
}

void ShellView::MaybeLoadMoreLibraryTracks()
{
    auto const& snapshotState = m_catalogDomainState.snapshotState;
    auto const scrollViewer = m_catalogDomainState.viewportInteractionState.libraryTracks.viewport.try_as<ScrollViewer>();
    if (!scrollViewer ||
        !::Stereo2Spatial::ShellCatalogViewport::ShouldLoadMore(
            snapshotState.LatestSnapshot().libraryTracksFullyLoaded,
            m_catalogDomainState.collectionPresenterState.visibleLibraryTrackCount,
            snapshotState.TotalProjectedLibraryTrackCount(!m_catalogDomainState.searchQuery.empty()),
            ::Stereo2Spatial::IsNearIncrementalLoadThreshold(
                scrollViewer.ScrollableHeight(),
                scrollViewer.VerticalOffset())))
    {
        return;
    }

    auto const nextCount = ::Stereo2Spatial::ShellCatalogViewport::ResolveNextIncrementalVisibleCount(
        m_catalogDomainState.collectionPresenterState.visibleLibraryTrackCount,
        kInitialLibraryTrackPageSize,
        kLibraryTrackPageIncrement);
    EnsureLibraryTrackVisibleCount(nextCount);
}

void ShellView::MaybeLoadMoreHistoryJobs()
{
    auto const& snapshotState = m_catalogDomainState.snapshotState;
    auto const scrollViewer = m_catalogDomainState.viewportInteractionState.historyJobs.viewport.try_as<ScrollViewer>();
    if (!scrollViewer ||
        !::Stereo2Spatial::ShellCatalogViewport::ShouldLoadMore(
            snapshotState.LatestSnapshot().historyJobsFullyLoaded,
            m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount,
            snapshotState.TotalProjectedHistoryJobCount(!m_catalogDomainState.searchQuery.empty()),
            ::Stereo2Spatial::IsNearIncrementalLoadThreshold(
                scrollViewer.ScrollableHeight(),
                scrollViewer.VerticalOffset())))
    {
        return;
    }

    auto const nextCount = ::Stereo2Spatial::ShellCatalogViewport::ResolveNextIncrementalVisibleCount(
        m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount,
        kInitialHistoryJobPageSize,
        kHistoryJobPageIncrement);
    EnsureHistoryJobVisibleCount(nextCount);
}
} // namespace winrt::Stereo2Spatial::implementation
