#pragma once

#include "Shell/Catalog/CatalogLoader.h"
#include "Shell/Snapshot/SnapshotPublicationPlan.h"
#include "Shell/Snapshot/SnapshotState.h"

#include <exception>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
enum class ShellVisibleLibraryTrackUpdateResult : int;

struct ShellCatalogProjectionOperationState
{
    bool libraryTrackPageLoadInFlight = false;
    bool historyJobPageLoadInFlight = false;
};

enum class ShellCatalogProjectionBusyState : uint8_t
{
    LibraryTrackPageLoad,
    HistoryJobPageLoad,
};

struct ShellCatalogProjectionOperationAccess
{
    std::function<bool(ShellCatalogProjectionBusyState busyState)> isBusy;
    std::function<void(ShellCatalogProjectionBusyState busyState, bool value)> setBusy;
};

inline ShellCatalogProjectionOperationAccess BindShellCatalogProjectionOperationState(
    ShellCatalogProjectionOperationState& state)
{
    return ShellCatalogProjectionOperationAccess{
        .isBusy =
            [&state](ShellCatalogProjectionBusyState const busyState)
        {
            switch (busyState)
            {
            case ShellCatalogProjectionBusyState::LibraryTrackPageLoad:
                return state.libraryTrackPageLoadInFlight;
            case ShellCatalogProjectionBusyState::HistoryJobPageLoad:
                return state.historyJobPageLoadInFlight;
            }

            return false;
        },
        .setBusy =
            [&state](ShellCatalogProjectionBusyState const busyState, bool const value)
        {
            switch (busyState)
            {
            case ShellCatalogProjectionBusyState::LibraryTrackPageLoad:
                state.libraryTrackPageLoadInFlight = value;
                break;
            case ShellCatalogProjectionBusyState::HistoryJobPageLoad:
                state.historyJobPageLoadInFlight = value;
                break;
            }
        },
    };
}

struct ShellCatalogProjectionCommandContext
{
    std::wstring stateRootPath;
    ShellSnapshotState& snapshotState;
    std::function<ShellViewProjectionOptions()> currentProjectionOptions;
    std::function<void(std::vector<LibraryTrackSnapshot> const& libraryTracks)> reconcileLibraryTracksView;
    std::function<void(std::vector<LibraryQueueSnapshot> const& libraryQueue)> reconcileLibraryQueueView;
    std::function<void(std::vector<HistoryJobSnapshot> const& historyJobs)> reconcileHistoryJobsView;
    std::function<void(ShellSnapshotPublicationPlan const& plan)> applyPublicationPlan;
    std::function<ShellVisibleLibraryTrackUpdateResult(int64_t trackId, LibraryTrackSnapshot const& snapshot)> tryApplyVisibleLibraryTrackSnapshot;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
    std::function<ShellLibraryTrackPageResult(
        std::wstring_view stateRootPath,
        ShellViewProjectionOptions const& projectionOptions,
        uint32_t offset,
        uint32_t limit)>
        loadLibraryTrackPage;
    std::function<ShellHistoryJobPageResult(
        std::wstring_view stateRootPath,
        std::wstring_view searchQuery,
        uint32_t offset,
        uint32_t limit)>
        loadHistoryJobPage;
};

void ExecuteRefreshProjectedLibraryTracksView(
    ShellCatalogProjectionCommandContext const& context);
void ExecuteRefreshProjectedLibraryQueueView(
    ShellCatalogProjectionCommandContext const& context);
void ExecuteRefreshProjectedHistoryJobsView(
    ShellCatalogProjectionCommandContext const& context);
void ExecuteApplyProjectedLibraryTrackUpdate(
    ShellCatalogProjectionCommandContext const& context,
    LibraryTrackSnapshot const& snapshot);
void ExecuteApplyProjectedLibraryTrackUpdates(
    ShellCatalogProjectionCommandContext const& context,
    std::vector<LibraryTrackSnapshot> const& snapshots);
winrt::Windows::Foundation::IAsyncAction ExecuteEnsureLibraryTracksLoadedCommandAsync(
    ShellCatalogProjectionCommandContext context,
    ShellCatalogProjectionOperationAccess operationAccess,
    uint32_t desiredCount,
    uint32_t pageIncrement);
winrt::Windows::Foundation::IAsyncAction ExecuteEnsureHistoryJobsLoadedCommandAsync(
    ShellCatalogProjectionCommandContext context,
    ShellCatalogProjectionOperationAccess operationAccess,
    uint32_t desiredCount,
    uint32_t pageIncrement);
} // namespace Stereo2Spatial
