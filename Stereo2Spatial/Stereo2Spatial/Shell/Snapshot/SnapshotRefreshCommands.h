#pragma once

#include "Shell/Catalog/CatalogLoader.h"
#include "Shell/Refresh/RefreshCoordinator.h"

#include <exception>
#include <functional>
#include <string_view>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellSnapshotRefreshSchedulerContext
{
    ShellRefreshCoordinator& refreshCoordinator;
    std::function<bool()> hasLoadedSnapshot;
    std::function<void()> scheduleQueuedRefresh;
    std::function<void()> refreshSnapshotAsync;
    std::function<void()> reprojectSnapshotAsync;
};

struct ShellSnapshotRefreshCommandContext
{
    ShellRefreshCoordinator& refreshCoordinator;
    std::function<ShellSnapshotRefreshRequest()> buildRefreshRequest;
    std::function<void(ShellSnapshotRefreshRequest const& request)> beforeRefreshLoad;
    std::function<void()> afterSnapshotPublished;
    std::function<ShellSnapshotRefreshResult(ShellSnapshotRefreshRequest const& request)> loadSnapshot;
    std::function<ShellDataSnapshot()> latestSnapshot;
    std::function<ShellViewProjectionOptions()> currentProjectionOptions;
    std::function<uint64_t()> snapshotVersion;
    std::function<ShellViewProjectedSnapshot(
        ShellDataSnapshot const& snapshot,
        ShellViewProjectionOptions const& projectionOptions)>
        reprojectSnapshot;
    std::function<void(ShellSnapshotRefreshResult&& refreshResult)> applyLoadedSnapshot;
    std::function<void(ShellViewProjectedSnapshot&& projectedSnapshot)> applyProjectedSnapshot;
    std::function<void(bool raiseStablePropertyChanges)> publishSnapshot;
    std::function<void()> ensureStartupQueuePump;
    std::function<void()> scheduleQueuedRefresh;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

void QueueShellRefreshWork(
    ShellSnapshotRefreshSchedulerContext const& context,
    bool requiresReload);
void StartQueuedShellRefresh(
    ShellSnapshotRefreshSchedulerContext const& context);
winrt::Windows::Foundation::IAsyncAction ExecuteRefreshSnapshotCommandAsync(
    ShellSnapshotRefreshCommandContext context);
winrt::Windows::Foundation::IAsyncAction ExecuteReprojectSnapshotCommandAsync(
    ShellSnapshotRefreshCommandContext context);
} // namespace Stereo2Spatial
