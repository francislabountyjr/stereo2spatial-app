#include "pch.h"

#include "Shell/Snapshot/SnapshotRefreshRuntimeFactory.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Catalog/CatalogLoader.h"
#include "Shell/Startup/ShellStartupCoordinator.h"

#include <string>
#include <utility>

namespace
{
bool SettingsVisible(
    Stereo2Spatial::ShellSnapshotRefreshRuntimeServices const& services)
{
    return services.currentSection &&
           services.currentSection() == Stereo2Spatial::ShellViewSection::Settings;
}

Stereo2Spatial::ShellViewProjectionOptions CurrentProjectionOptions(
    Stereo2Spatial::ShellSnapshotRefreshRuntimeServices const& services)
{
    if (services.currentProjectionOptions)
    {
        return services.currentProjectionOptions();
    }

    return {};
}

std::wstring SearchQuery(
    Stereo2Spatial::ShellSnapshotRefreshRuntimeServices const& services)
{
    auto const projectionOptions = CurrentProjectionOptions(services);
    if (services.searchQuery)
    {
        return services.searchQuery();
    }

    return projectionOptions.searchQuery;
}

void LogStartupCheckpoint(
    Stereo2Spatial::ShellSnapshotRefreshRuntimeServices const& services,
    std::wstring_view const checkpoint,
    std::wstring_view const details = {})
{
    if (services.logStartupCheckpoint)
    {
        services.logStartupCheckpoint(checkpoint, details);
    }
}

void ScheduleQueuedRefresh(
    Stereo2Spatial::ShellSnapshotRefreshRuntimeServices const& services)
{
    Stereo2Spatial::ExecuteScheduleQueuedRefreshInteraction(
        Stereo2Spatial::BuildShellRefreshInteractionContext(services));
}
} // namespace

namespace Stereo2Spatial
{
ShellSnapshotRefreshSchedulerContext BuildShellSnapshotRefreshSchedulerContext(
    ShellSnapshotRefreshRuntimeServices const& services)
{
    return ShellSnapshotRefreshSchedulerContext{
        .refreshCoordinator = services.refreshCoordinator,
        .hasLoadedSnapshot =
            [&snapshotState = services.snapshotState]()
        {
            return snapshotState.HasLoadedSnapshot();
        },
        .scheduleQueuedRefresh =
            [services]()
        {
            ScheduleQueuedRefresh(services);
        },
        .refreshSnapshotAsync = services.refreshSnapshotAsync,
        .reprojectSnapshotAsync = services.reprojectSnapshotAsync,
    };
}

ShellRefreshInteractionContext BuildShellRefreshInteractionContext(
    ShellSnapshotRefreshRuntimeServices const& services)
{
    return ShellRefreshInteractionContext{
        .buildRefreshSchedulerContext =
            [services]()
        {
            return BuildShellSnapshotRefreshSchedulerContext(services);
        },
        .restartRefreshTimer = services.restartRefreshTimer,
        .updateActionSummary = services.updateActionSummary,
    };
}

ShellSnapshotRefreshCommandContext BuildShellSnapshotRefreshCommandContext(
    ShellSnapshotRefreshRuntimeServices const& services)
{
    return ShellSnapshotRefreshCommandContext{
        .refreshCoordinator = services.refreshCoordinator,
        .buildRefreshRequest =
            [services]()
        {
            auto const projectionOptions = CurrentProjectionOptions(services);

            ShellSnapshotRefreshRequest refreshRequest;
            refreshRequest.stateRootPath =
                services.stateRootPath
                    ? *services.stateRootPath
                    : std::wstring{};
            refreshRequest.selectedModelPathHint =
                services.selectedModelPath
                    ? services.selectedModelPath()
                    : std::wstring{};
            refreshRequest.projectionOptions = projectionOptions;
            refreshRequest.loadOptions.searchQuery = SearchQuery(services);
            refreshRequest.loadOptions.autoDeleteSpatialArtifactEnabled =
                projectionOptions.autoDeleteSpatialArtifactEnabled;
            refreshRequest.loadOptions.autoSkipBinauralArtifactEnabled =
                projectionOptions.autoSkipBinauralArtifactEnabled;
            refreshRequest.loadOptions.initialLibraryTrackCount =
                services.initialLibraryTrackCount;
            refreshRequest.loadOptions.initialHistoryJobCount =
                services.initialHistoryJobCount;
            refreshRequest.loadOptions.loadModelInventory =
                SettingsVisible(services) &&
                services.loadFullModelInventoryInSettings &&
                services.loadFullModelInventoryInSettings();
            return refreshRequest;
        },
        .beforeRefreshLoad =
            [services](ShellSnapshotRefreshRequest const& refreshRequest)
        {
            if (!services.startupCoordinator.TakeInitialSnapshotRefreshLog())
            {
                return;
            }

            LogStartupCheckpoint(
                services,
                L"initial_snapshot_refresh_started",
                L"settings_visible=" +
                    std::wstring(SettingsVisible(services) ? L"true" : L"false") +
                    L"; selected_model_present=" +
                    std::wstring(
                        refreshRequest.selectedModelPathHint.empty() ? L"false" : L"true"));
        },
        .afterSnapshotPublished =
            [services]()
        {
            if (!services.startupCoordinator.TakeInitialSnapshotPublishedLog())
            {
                return;
            }

            auto const& latestSnapshot = services.snapshotState.LatestSnapshot();
            LogStartupCheckpoint(
                services,
                L"initial_snapshot_published",
                L"tracks=" +
                    std::to_wstring(latestSnapshot.libraryTracks.size()) +
                    L"/" +
                    std::to_wstring(latestSnapshot.libraryTrackTotalCount) +
                    L"; history=" +
                    std::to_wstring(latestSnapshot.historyJobs.size()) +
                    L"/" +
                    std::to_wstring(latestSnapshot.historyJobTotalCount));
        },
        .loadSnapshot =
            [loadSnapshot = services.loadSnapshot](ShellSnapshotRefreshRequest const& refreshRequest)
        {
            if (loadSnapshot)
            {
                return loadSnapshot(refreshRequest);
            }

            return ShellCatalogLoader::LoadSnapshot(refreshRequest);
        },
        .latestSnapshot =
            [&snapshotState = services.snapshotState]()
        {
            return snapshotState.LatestSnapshot();
        },
        .currentProjectionOptions =
            [services]()
        {
            return CurrentProjectionOptions(services);
        },
        .snapshotVersion =
            [&snapshotState = services.snapshotState]()
        {
            return snapshotState.Version();
        },
        .reprojectSnapshot =
            [reprojectSnapshot = services.reprojectSnapshot](
                ShellDataSnapshot const& snapshot,
                ShellViewProjectionOptions const& projectionOptions)
        {
            if (reprojectSnapshot)
            {
                return reprojectSnapshot(snapshot, projectionOptions);
            }

            return ShellCatalogLoader::ReprojectSnapshot(
                snapshot,
                projectionOptions);
        },
        .applyLoadedSnapshot =
            [services](ShellSnapshotRefreshResult&& refreshResult)
        {
            services.snapshotState.ApplyLoadedSnapshot(
                std::move(refreshResult.snapshot),
                std::move(refreshResult.projectedSnapshot));

            auto const& latestSnapshot = services.snapshotState.LatestSnapshot();
            if (services.stateRootPath)
            {
                *services.stateRootPath = latestSnapshot.stateRootPath;
            }
            if (services.managedModelsPath)
            {
                *services.managedModelsPath = latestSnapshot.managedModelsPath;
            }
            if (services.hrtfAssetsPath)
            {
                *services.hrtfAssetsPath = latestSnapshot.stateRootPath + L"\\hrtfs";
            }
            if (services.outputsPath)
            {
                *services.outputsPath = latestSnapshot.outputsPath;
            }
            if (services.logsPath)
            {
                *services.logsPath = latestSnapshot.logsPath;
            }

            LogDiagnosticsInfo(
                L"shell.snapshot_loaded",
                L"Shell snapshot loaded.",
                L"state_root=" + latestSnapshot.stateRootPath +
                    L"; roots=" + std::to_wstring(latestSnapshot.libraryRoots.size()) +
                    L"; tracks=" + std::to_wstring(latestSnapshot.libraryTracks.size()) +
                    L"/" + std::to_wstring(latestSnapshot.libraryTrackTotalCount) +
                    L"; queue=" + std::to_wstring(latestSnapshot.libraryQueue.size()) +
                    L"; history=" + std::to_wstring(latestSnapshot.historyJobs.size()) +
                    L"/" + std::to_wstring(latestSnapshot.historyJobTotalCount) +
                    L"; models=" + std::to_wstring(latestSnapshot.modelInventory.size()) +
                    L"/" + std::to_wstring(latestSnapshot.modelInventoryTotalCount));
        },
        .applyProjectedSnapshot =
            [&snapshotState = services.snapshotState](ShellViewProjectedSnapshot&& projectedSnapshot)
        {
            snapshotState.ApplyProjectedSnapshot(std::move(projectedSnapshot));
        },
        .publishSnapshot = services.publishSnapshot,
        .ensureStartupQueuePump = services.ensureStartupQueuePump,
        .scheduleQueuedRefresh =
            [services]()
        {
            ScheduleQueuedRefresh(services);
        },
        .updateActionSummary = services.updateActionSummary,
        .reportUnexpectedAsyncFailure = services.reportUnexpectedAsyncFailure,
    };
}
} // namespace Stereo2Spatial
