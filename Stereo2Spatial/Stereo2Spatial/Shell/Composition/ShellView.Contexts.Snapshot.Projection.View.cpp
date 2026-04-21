#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogCollectionPresenter.h"
#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Snapshot/SnapshotPublicationCommands.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigureCatalogProjectionViewContext(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext& context,
    std::function<::Stereo2Spatial::ShellCatalogCollectionPresenterContext()> const& buildCatalogCollectionPresenterContext,
    std::function<::Stereo2Spatial::ShellSnapshotPublicationCommandContext()> const& buildSnapshotPublicationCommandContext,
    uint32_t const initialLibraryTrackPageSize,
    uint32_t const initialHistoryJobPageSize)
{
    context.reconcileLibraryTracksView =
        [buildCatalogCollectionPresenterContext, initialLibraryTrackPageSize](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& libraryTracks)
    {
        ::Stereo2Spatial::ReconcileLibraryTracksCollection(
            buildCatalogCollectionPresenterContext(),
            libraryTracks,
            initialLibraryTrackPageSize);
    };
    context.reconcileLibraryQueueView =
        [buildCatalogCollectionPresenterContext](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const& libraryQueue)
    {
        ::Stereo2Spatial::ReconcileLibraryQueueCollection(
            buildCatalogCollectionPresenterContext(),
            libraryQueue);
    };
    context.reconcileHistoryJobsView =
        [buildCatalogCollectionPresenterContext, initialHistoryJobPageSize](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const& historyJobs)
    {
        ::Stereo2Spatial::ReconcileHistoryJobsCollection(
            buildCatalogCollectionPresenterContext(),
            historyJobs,
            initialHistoryJobPageSize);
    };
    context.applyPublicationPlan =
        [buildSnapshotPublicationCommandContext](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
    {
        ::Stereo2Spatial::ExecuteApplySnapshotPublicationPlan(
            buildSnapshotPublicationCommandContext(),
            plan);
    };
    context.tryApplyVisibleLibraryTrackSnapshot =
        [buildCatalogCollectionPresenterContext](int64_t const trackId, ::Stereo2Spatial::LibraryTrackSnapshot const& projectedTrack)
    {
        return ::Stereo2Spatial::TryApplyVisibleLibraryTrackSnapshot(
            buildCatalogCollectionPresenterContext(),
            trackId,
            projectedTrack);
    };
}
} // namespace winrt::Stereo2Spatial::implementation
