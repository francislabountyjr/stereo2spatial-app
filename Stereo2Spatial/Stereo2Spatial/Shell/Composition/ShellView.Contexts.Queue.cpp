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
::Stereo2Spatial::ShellLibraryQueueCommandContext ShellView::BuildLibraryQueueCommandContext(
    std::optional<::Stereo2Spatial::ResolvedGenerationQueueOverrides> generationOverrides,
    std::optional<::Stereo2Spatial::ShellSelectedModelDetails> selectedModelSnapshot,
    std::optional<std::vector<int64_t>> selectedTrackIdsSnapshot)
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
        [this, selectedModelSnapshot = std::move(selectedModelSnapshot)]()
        -> std::optional<::Stereo2Spatial::ShellSelectedModelDetails>
    {
        if (selectedModelSnapshot.has_value())
        {
            return selectedModelSnapshot;
        }
        return ::Stereo2Spatial::BuildShellSelectedModelDetails(
            m_generationAssetsDomainState.selectedModel);
    };
    context.projectedLibraryTracks =
        [this]()
    {
        return m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks;
    };
    context.selectedLibraryTrackIds =
        [this, selectedTrackIdsSnapshot = std::move(selectedTrackIdsSnapshot)]()
    {
        if (selectedTrackIdsSnapshot.has_value())
        {
            return *selectedTrackIdsSnapshot;
        }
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
        [this, generationOverrides]()
    {
        if (generationOverrides.has_value())
        {
            return generationOverrides->solverId;
        }
        return m_configurationDomainState.settingsCoordinator.GenerationSolverId();
    };
    context.generationSolverSteps =
        [this, generationOverrides]()
    {
        if (generationOverrides.has_value())
        {
            return generationOverrides->solverSteps;
        }
        return m_configurationDomainState.settingsCoordinator.GenerationSolverSteps();
    };
    context.generationSamplingOrderId =
        [this]()
    {
        return m_configurationDomainState.settingsCoordinator.GenerationSamplingOrderId();
    };
    context.generationMixStyleValues =
        [this, generationOverrides]() -> std::optional<std::vector<float>>
    {
        if (generationOverrides.has_value())
        {
            return generationOverrides->mixStyle;
        }

        auto const selectedModel = m_generationAssetsDomainState.selectedModel;
        if (!selectedModel || !selectedModel.HasCapabilities())
        {
            return std::nullopt;
        }

        auto const architecture =
            selectedModel.Architecture() == winrt::Stereo2Spatial::ModelArchitecture::Waveform
                ? s2s::model::SpatialModelArchitecture::Waveform
                : s2s::model::SpatialModelArchitecture::LegacyVae;
        auto const outputMode =
            selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
                ? s2s::model::SpatialOutputMode::DirectBinaural
                : s2s::model::SpatialOutputMode::SpeakerLayout;
        return m_configurationDomainState.settingsCoordinator.GenerationMixStyleValues(
            architecture,
            outputMode,
            selectedModel.TargetChannels(),
            selectedModel.MixStyleDim());
    };
    context.generationMixStyleLabel =
        [this, generationOverrides]()
    {
        if (generationOverrides.has_value())
        {
            return generationOverrides->mixStyleLabel;
        }

        auto const selectedModel = m_generationAssetsDomainState.selectedModel;
        if (!selectedModel || !selectedModel.SupportsMixStyleConditioning())
        {
            return std::wstring{};
        }
        auto const architecture = s2s::model::SpatialModelArchitecture::Waveform;
        auto const outputMode =
            selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
                ? s2s::model::SpatialOutputMode::DirectBinaural
                : s2s::model::SpatialOutputMode::SpeakerLayout;
        if (!m_configurationDomainState.settingsCoordinator.GenerationMixStyleValues(
                                                               architecture,
                                                               outputMode,
                                                               selectedModel.TargetChannels(),
                                                               selectedModel.MixStyleDim())
                 .has_value())
        {
            return std::wstring{};
        }
        return m_configurationDomainState.settingsCoordinator.GenerationMixStyleDisplayName();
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
