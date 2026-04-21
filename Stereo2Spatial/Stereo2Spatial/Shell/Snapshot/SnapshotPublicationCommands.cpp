#include "pch.h"
#include "Shell/Snapshot/SnapshotPublicationCommands.h"

#include "Diagnostics/DiagnosticsService.h"

#include <string>
#include <stdexcept>

namespace
{
class ApplyingSnapshotGuard
{
  public:
    explicit ApplyingSnapshotGuard(
        ::Stereo2Spatial::ShellSnapshotPublicationOperationState& operationState) noexcept
        : m_operationState(operationState), m_previousApplyingSnapshot(operationState.applyingSnapshot)
    {
        m_operationState.applyingSnapshot = true;
    }

    ApplyingSnapshotGuard(ApplyingSnapshotGuard const&) = delete;
    ApplyingSnapshotGuard& operator=(ApplyingSnapshotGuard const&) = delete;

    ~ApplyingSnapshotGuard()
    {
        m_operationState.applyingSnapshot = m_previousApplyingSnapshot;
    }

  private:
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState& m_operationState;
    bool m_previousApplyingSnapshot = false;
};

template <typename TCallback>
void RequireCallback(
    TCallback const& callback,
    char const* const callbackName)
{
    if (!callback)
    {
        throw std::logic_error(std::string("Required callback missing: ") + callbackName);
    }
}

template <typename TAction>
void ExecutePublicationStep(
    std::wstring_view const diagnosticsEventName,
    std::wstring_view const diagnosticsMessage,
    TAction&& action)
{
    try
    {
        action();
    }
    catch (winrt::hresult_error const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            diagnosticsEventName,
            diagnosticsMessage,
            error);
        throw;
    }
    catch (std::exception const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            diagnosticsEventName,
            diagnosticsMessage,
            error);
        throw;
    }
    catch (...)
    {
        ::Stereo2Spatial::LogDiagnosticsUnknownException(
            diagnosticsEventName,
            diagnosticsMessage);
        throw;
    }
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteRestoreSelectionsFromSnapshot(
    ShellSelectionRestoreCommandContext const& context)
{
    RequireCallback(context.visibleLibraryTrackIds, "visibleLibraryTrackIds");
    RequireCallback(context.selectedLibraryTrackIds, "selectedLibraryTrackIds");
    RequireCallback(context.selectedLibraryTrackId, "selectedLibraryTrackId");
    RequireCallback(context.visibleModelPaths, "visibleModelPaths");
    RequireCallback(context.selectedModelPath, "selectedModelPath");
    RequireCallback(context.pathMatches, "pathMatches");
    RequireCallback(context.applyLibraryTrackSelection, "applyLibraryTrackSelection");
    RequireCallback(context.applyModelSelection, "applyModelSelection");

    auto const restorePlan = BuildShellSelectionRestorePlan(
        context.visibleLibraryTrackIds(),
        context.selectedLibraryTrackIds(),
        context.selectedLibraryTrackId(),
        context.visibleModelPaths(),
        context.selectedModelPath(),
        [&](std::wstring_view const left, std::wstring_view const right)
        {
            return context.pathMatches(left, right);
        });

    auto const currentSelectedLibraryTrackIds = context.selectedLibraryTrackIds();
    auto const currentSelectedLibraryTrackId = context.selectedLibraryTrackId();
    if (restorePlan.hasPrimaryLibraryTrack ||
        !restorePlan.selectedLibraryTrackIds.empty() ||
        currentSelectedLibraryTrackId != 0 ||
        !currentSelectedLibraryTrackIds.empty())
    {
        context.applyLibraryTrackSelection(
            restorePlan.hasPrimaryLibraryTrack
                ? std::optional<uint32_t>(restorePlan.primaryLibraryTrackIndex)
                : std::nullopt,
            restorePlan.selectedLibraryTrackIndices,
            restorePlan.selectedLibraryTrackIds);
    }

    auto const currentSelectedModelPath = context.selectedModelPath();
    if (restorePlan.hasSelectedModel || !currentSelectedModelPath.empty())
    {
        context.applyModelSelection(
            restorePlan.hasSelectedModel
                ? std::optional<uint32_t>(restorePlan.selectedModelIndex)
                : std::nullopt);
    }
}

void ExecuteApplySnapshotPublicationPlan(
    ShellSnapshotPublicationCommandContext const& context,
    ShellSnapshotPublicationPlan const& plan)
{
    if (plan.restoreSelections)
    {
        RequireCallback(context.restoreSelectionsFromSnapshot, "restoreSelectionsFromSnapshot");
        ExecutePublicationStep(
            L"shell.publish_snapshot.restore_selections",
            L"Snapshot publication failed while restoring selections from the projected snapshot.",
            [&]()
            {
                context.restoreSelectionsFromSnapshot();
            });
    }

    if (plan.raiseSnapshotPropertyChanges)
    {
        RequireCallback(context.raiseSnapshotPropertyChanges, "raiseSnapshotPropertyChanges");
        ExecutePublicationStep(
            L"shell.publish_snapshot.raise_snapshot_properties",
            L"Snapshot publication failed while raising stable snapshot properties.",
            [&]()
            {
                context.raiseSnapshotPropertyChanges();
            });
    }
    else if (plan.raiseProjectionPropertyChanges)
    {
        RequireCallback(context.raiseProjectionPropertyChanges, "raiseProjectionPropertyChanges");
        ExecutePublicationStep(
            L"shell.publish_snapshot.raise_projection_properties",
            L"Snapshot publication failed while raising projected snapshot properties.",
            [&]()
            {
                context.raiseProjectionPropertyChanges();
            });
    }
    else
    {
        auto const raiseTargetedPropertyChanged =
            [&](std::wstring_view const propertyName)
        {
            RequireCallback(context.raisePropertyChanged, "raisePropertyChanged");
            ExecutePublicationStep(
                L"shell.publish_snapshot.raise_targeted_property",
                std::wstring(L"Snapshot publication failed while raising targeted property: ") +
                    std::wstring(propertyName),
                [&]()
                {
                    context.raisePropertyChanged(propertyName);
                });
        };

        if (plan.raiseLibraryTrackCollectionProperty)
        {
            raiseTargetedPropertyChanged(L"LibraryTracks");
        }
        if (plan.raiseLibraryTrackStateProperties)
        {
            raiseTargetedPropertyChanged(L"HasLibraryTracks");
            raiseTargetedPropertyChanged(L"IsLibraryEmpty");
        }
        if (plan.raiseLibraryQueueCollectionProperty)
        {
            raiseTargetedPropertyChanged(L"LibraryQueue");
        }
        if (plan.raiseLibraryQueueStateProperties)
        {
            raiseTargetedPropertyChanged(L"HasLibraryQueue");
            raiseTargetedPropertyChanged(L"IsLibraryQueueEmpty");
        }
        if (plan.raiseHistoryCollectionProperty)
        {
            raiseTargetedPropertyChanged(L"HistoryJobs");
        }
        if (plan.raiseHistoryStateProperties)
        {
            raiseTargetedPropertyChanged(L"HasHistoryJobs");
            raiseTargetedPropertyChanged(L"IsHistoryEmpty");
        }
        if (plan.raiseLibraryPropertyChanges)
        {
            RequireCallback(context.raiseLibraryPropertyChanges, "raiseLibraryPropertyChanges");
            ExecutePublicationStep(
                L"shell.publish_snapshot.raise_library_properties",
                L"Snapshot publication failed while raising library property changes.",
                [&]()
                {
                    context.raiseLibraryPropertyChanges();
                });
        }
        if (plan.raisePlaybackPropertyChanges)
        {
            RequireCallback(context.raisePlaybackPropertyChanges, "raisePlaybackPropertyChanges");
            ExecutePublicationStep(
                L"shell.publish_snapshot.raise_playback_properties",
                L"Snapshot publication failed while raising playback property changes.",
                [&]()
                {
                    context.raisePlaybackPropertyChanges();
                });
        }
        if (plan.raiseGenerationPropertyChanges)
        {
            RequireCallback(context.raiseGenerationPropertyChanges, "raiseGenerationPropertyChanges");
            ExecutePublicationStep(
                L"shell.publish_snapshot.raise_generation_properties",
                L"Snapshot publication failed while raising generation property changes.",
                [&]()
                {
                    context.raiseGenerationPropertyChanges();
                });
        }
    }

    if (plan.scheduleLibraryTrackContinuation)
    {
        RequireCallback(context.scheduleLibraryTrackContinuation, "scheduleLibraryTrackContinuation");
        ExecutePublicationStep(
            L"shell.publish_snapshot.schedule_library_continuation",
            L"Snapshot publication failed while scheduling library track continuation.",
            [&]()
            {
                context.scheduleLibraryTrackContinuation();
            });
    }

    if (plan.scheduleHistoryContinuation)
    {
        RequireCallback(context.scheduleHistoryContinuation, "scheduleHistoryContinuation");
        ExecutePublicationStep(
            L"shell.publish_snapshot.schedule_history_continuation",
            L"Snapshot publication failed while scheduling history continuation.",
            [&]()
            {
                context.scheduleHistoryContinuation();
            });
    }
}

void ExecutePublishSnapshotCommand(
    ShellSnapshotPublicationCommandContext const& context,
    bool const raiseStablePropertyChanges)
{
    RequireCallback(context.reconcileLibraryRootsView, "reconcileLibraryRootsView");
    RequireCallback(context.reconcileLibraryTracksView, "reconcileLibraryTracksView");
    RequireCallback(context.reconcileLibraryQueueView, "reconcileLibraryQueueView");
    RequireCallback(context.reconcileHistoryJobsView, "reconcileHistoryJobsView");
    RequireCallback(context.reconcileModelInventoryView, "reconcileModelInventoryView");

    auto const publicationPlan = BuildShellSnapshotPublicationPlan(
        raiseStablePropertyChanges
            ? ShellSnapshotPublicationKind::FullStable
            : ShellSnapshotPublicationKind::FullProjection);
    ApplyingSnapshotGuard const applyingSnapshotGuard(context.operationState);

    ExecutePublicationStep(
        L"shell.publish_snapshot.reconcile_library_roots",
        L"Snapshot publication failed while reconciling library roots.",
        [&]()
        {
            context.reconcileLibraryRootsView(
                context.snapshotState.ProjectedSnapshot().libraryRoots);
        });
    ExecutePublicationStep(
        L"shell.publish_snapshot.reconcile_library_tracks",
        L"Snapshot publication failed while reconciling library tracks.",
        [&]()
        {
            context.reconcileLibraryTracksView(
                context.snapshotState.ProjectedSnapshot().libraryTracks);
        });
    ExecutePublicationStep(
        L"shell.publish_snapshot.reconcile_library_queue",
        L"Snapshot publication failed while reconciling library queue.",
        [&]()
        {
            context.reconcileLibraryQueueView(
                context.snapshotState.ProjectedSnapshot().libraryQueue);
        });
    ExecutePublicationStep(
        L"shell.publish_snapshot.reconcile_history_jobs",
        L"Snapshot publication failed while reconciling history jobs.",
        [&]()
        {
            context.reconcileHistoryJobsView(
                context.snapshotState.ProjectedSnapshot().historyJobs);
        });
    ExecutePublicationStep(
        L"shell.publish_snapshot.reconcile_model_inventory",
        L"Snapshot publication failed while reconciling model inventory.",
        [&]()
        {
            context.reconcileModelInventoryView(
                context.snapshotState.ProjectedSnapshot().modelInventory);
        });
    ExecutePublicationStep(
        L"shell.publish_snapshot.apply_plan",
        L"Snapshot publication failed while applying publication plan.",
        [&]()
        {
            ExecuteApplySnapshotPublicationPlan(context, publicationPlan);
        });
}
} // namespace Stereo2Spatial
