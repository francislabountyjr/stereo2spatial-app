#include "pch.h"

#include "Shell/Snapshot/SnapshotPublicationRuntimeFactory.h"

namespace
{
void RunOnDispatcherOrInline(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher &&
        dispatcher.TryEnqueue([action]()
                              { action(); }))
    {
        return;
    }

    action();
}
} // namespace

namespace Stereo2Spatial
{
ShellSnapshotPublicationCommandContext BuildShellSnapshotPublicationCommandContext(
    ShellSnapshotPublicationRuntimeServices const& services)
{
    ShellSnapshotPublicationCommandContext context{
        services.operationState,
        services.snapshotState,
    };
    context.reconcileLibraryRootsView =
        [services](std::vector<LibraryRootSnapshot> const& libraryRoots)
    {
        ReconcileLibraryRootsCollection(
            services.buildCatalogCollectionPresenterContext(),
            libraryRoots);
    };
    context.reconcileLibraryTracksView =
        [services](std::vector<LibraryTrackSnapshot> const& libraryTracks)
    {
        ReconcileLibraryTracksCollection(
            services.buildCatalogCollectionPresenterContext(),
            libraryTracks,
            services.initialLibraryTrackCount);
    };
    context.reconcileLibraryQueueView =
        [services](std::vector<LibraryQueueSnapshot> const& libraryQueue)
    {
        ReconcileLibraryQueueCollection(
            services.buildCatalogCollectionPresenterContext(),
            libraryQueue);
    };
    context.reconcileHistoryJobsView =
        [services](std::vector<HistoryJobSnapshot> const& historyJobs)
    {
        ReconcileHistoryJobsCollection(
            services.buildCatalogCollectionPresenterContext(),
            historyJobs,
            services.initialHistoryJobCount);
    };
    context.reconcileModelInventoryView =
        [services](std::vector<ModelInventorySnapshot> const& modelInventory)
    {
        ReconcileModelInventoryCollection(
            services.buildCatalogCollectionPresenterContext(),
            modelInventory);
    };
    context.restoreSelectionsFromSnapshot = services.restoreSelectionsFromSnapshot;
    context.raisePropertyChanged = services.raisePropertyChanged;
    context.raiseSnapshotPropertyChanges = services.raiseSnapshotPropertyChanges;
    context.raiseProjectionPropertyChanges = services.raiseProjectionPropertyChanges;
    context.raiseLibraryPropertyChanges = services.raiseLibraryPropertyChanges;
    context.raisePlaybackPropertyChanges = services.raisePlaybackPropertyChanges;
    context.raiseGenerationPropertyChanges = services.raiseGenerationPropertyChanges;
    context.scheduleLibraryTrackContinuation =
        [services]()
    {
        RunOnDispatcherOrInline(
            services.dispatcher,
            services.maybeLoadMoreLibraryTracks);
    };
    context.scheduleHistoryContinuation =
        [services]()
    {
        RunOnDispatcherOrInline(
            services.dispatcher,
            services.maybeLoadMoreHistoryJobs);
    };
    return context;
}
} // namespace Stereo2Spatial
