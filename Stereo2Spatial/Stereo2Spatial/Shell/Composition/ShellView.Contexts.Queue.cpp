#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Library/LibraryQueueRuntimeFactory.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellLibraryQueueCommandContext ShellView::BuildLibraryQueueCommandContext()
{
    auto const runtime = ::Stereo2Spatial::BuildShellLibraryQueueRuntime(
        ::Stereo2Spatial::ShellLibraryQueueRuntimeServices{
            .dispatcher = DispatcherQueue(),
            .progressState = m_playbackDomainState.progressInteractionState,
            .progressContext = BuildProgressInteractionContext(),
            .setLibraryQueueItemState =
                [this](
                    int64_t const queueJobId,
                    std::wstring_view const summary,
                    std::wstring_view const status,
                    bool const canPrioritize,
                    bool const canCancel,
                    bool const canRetry,
                    bool const canRemove)
            {
                SetLibraryQueueItemState(
                    queueJobId,
                    summary,
                    status,
                    canPrioritize,
                    canCancel,
                    canRetry,
                    canRemove);
            },
            .simulateGenerationForAutomation = m_lifecycleState.simulateGenerationForAutomation,
            .queueCompletionNotificationsEnabled =
                [this]()
            {
                return m_configurationDomainState.settingsCoordinator.QueueCompletionNotificationsEnabled();
            },
        });
    auto const weak = get_weak();
    ::Stereo2Spatial::ShellLibraryQueueCommandContext context{
        .stateRootPath = m_configurationDomainState.stateRootPath,
        .selectedHrtfPath = m_generationAssetsDomainState.selectedHrtfPath,
        .enqueueLibraryGenerationPlan =
            [](std::wstring_view const stateRootPath, auto const& request, auto const& plan)
        {
            return ::Stereo2Spatial::EnqueueLibraryGenerationPlan(
                stateRootPath,
                request,
                plan);
        },
        .deleteLibraryArtifacts =
            [](std::wstring_view const stateRootPath, auto const& plan, bool const deleteSpatialArtifacts, bool const deleteBinauralArtifacts)
        {
            return ::Stereo2Spatial::DeleteLibraryArtifacts(
                stateRootPath,
                plan,
                deleteSpatialArtifacts,
                deleteBinauralArtifacts);
        },
        .modifyLibraryQueueJob =
            [](std::wstring_view const stateRootPath, int64_t const queueJobId, auto const action)
        {
            return ::Stereo2Spatial::ModifyLibraryQueueJob(
                stateRootPath,
                queueJobId,
                action);
        },
        .executeNextLibraryQueueWorkerStep =
            [](auto const& stepContext)
        {
            return ::Stereo2Spatial::ExecuteNextLibraryQueueWorkerStep(stepContext);
        },
    };

    context.selectedModelDetails =
        [this]()
    {
        return ::Stereo2Spatial::BuildShellSelectedModelDetails(
            m_generationAssetsDomainState.selectedModel);
    };
    context.projectedLibraryTracks =
        [this]()
    {
        return m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks;
    };
    context.selectedLibraryTrackIds =
        [this]()
    {
        return m_catalogDomainState.selectedLibraryTrackIds;
    };
    context.autoDeleteSpatialArtifactEnabled =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.AutoDeleteSpatialArtifactEnabled();
    };
    context.autoSkipBinauralArtifactEnabled =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.AutoSkipBinauralArtifactEnabled();
    };
    context.generationSolverId =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.GenerationSolverId();
    };
    context.generationSolverSteps =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.GenerationSolverSteps();
    };
    context.generationSeed =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.GenerationSeed();
    };
    context.preferGpuEnabled =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.PreferGpuEnabled();
    };
    context.historySearchActive =
        [this]()
    {
        return !m_catalogDomainState.searchQuery.empty();
    };
    context.visibleHistoryJobCount =
        [this]()
    {
        return m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount;
    };
    context.queueWorkerAutomationDisabled =
        [this]()
    {
        return QueueWorkerAutomationDisabled();
    };

    context.startedQueueJob = runtime.startedQueueJob;
    context.reportQueueJobProgress = runtime.reportQueueJobProgress;
    context.clearQueueJobProgress = runtime.clearQueueJobProgress;
    context.updateActionSummary =
        [this](hstring const& summary)
    {
        UpdateActionSummary(summary);
    };
    context.pumpLibraryGenerationQueue =
        [weak]()
    {
        auto launch =
            [weak]() -> fire_and_forget
        {
            if (auto self = weak.get())
            {
                auto lifetime = self->get_strong();
                co_await ::Stereo2Spatial::ExecutePumpLibraryGenerationQueueCommandAsync(
                    self->BuildLibraryQueueCommandContext(),
                    ::Stereo2Spatial::BindShellLibraryQueueOperationState(
                        self->m_catalogDomainState.libraryQueueOperationState));
            }
        };
        launch();
    };
    context.queueRefresh =
        [this](hstring const& summary)
    {
        ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
            BuildRefreshInteractionContext(),
            summary);
    };
    context.reportUnexpectedAsyncFailure =
        [this](
            std::exception_ptr const& error,
            std::wstring_view const diagnosticsEventName,
            std::wstring_view const diagnosticsMessage,
            std::wstring_view const userSummary)
    {
        HandleUnexpectedAsyncFailure(
            error,
            diagnosticsEventName,
            diagnosticsMessage,
            userSummary);
    };
    context.upsertLatestLibraryTrackSnapshot =
        [this](::Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
    {
        m_catalogDomainState.snapshotState.UpsertLibraryTrackSnapshot(snapshot);
    };
    context.applyProjectedLibraryTrackUpdate =
        [this](::Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
    {
        ::Stereo2Spatial::ExecuteApplyProjectedLibraryTrackUpdate(
            BuildCatalogProjectionCommandContext(),
            snapshot);
    };
    context.applyProjectedLibraryTrackUpdates =
        [this](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& snapshots)
    {
        ::Stereo2Spatial::ExecuteApplyProjectedLibraryTrackUpdates(
            BuildCatalogProjectionCommandContext(),
            snapshots);
    };
    context.replaceLatestLibraryQueue =
        [this](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> queueSnapshots)
    {
        m_catalogDomainState.snapshotState.ReplaceLibraryQueue(std::move(queueSnapshots));
    };
    context.refreshProjectedLibraryQueueView =
        [this]()
    {
        ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(
            BuildCatalogProjectionCommandContext());
    };
    context.replaceLatestHistoryJobs =
        [this](
            std::vector<::Stereo2Spatial::HistoryJobSnapshot> historySnapshots,
            size_t const totalCount,
            bool const fullyLoaded)
    {
        m_catalogDomainState.snapshotState.ReplaceHistoryJobs(
            std::move(historySnapshots),
            totalCount,
            fullyLoaded);
    };
    context.refreshProjectedHistoryJobsView =
        [this]()
    {
        ::Stereo2Spatial::ExecuteRefreshProjectedHistoryJobsView(
            BuildCatalogProjectionCommandContext());
    };
    context.convertHistoryJobEntries =
        [this](std::vector<::Stereo2Spatial::GenerationJobHistoryEntry> const& historyEntries)
    {
        return ::Stereo2Spatial::ShellSnapshotState::ConvertHistoryJobEntries(historyEntries);
    };
    context.refreshNativeModelResidencyState =
        [this]()
    {
        RefreshNativeModelResidencyState();
    };
    context.makePreparedGenerationExecutor = runtime.makePreparedGenerationExecutor;
    context.executeQueueFinishedNotification = runtime.executeQueueFinishedNotification;
    return context;
}
} // namespace winrt::Stereo2Spatial::implementation
