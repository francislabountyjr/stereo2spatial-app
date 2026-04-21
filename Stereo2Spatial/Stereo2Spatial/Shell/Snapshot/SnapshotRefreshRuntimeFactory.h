#pragma once

#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Snapshot/SnapshotRefreshCommands.h"
#include "Shell/Snapshot/SnapshotState.h"
#include "Shell/Startup/ShellStartupCoordinator.h"

#include <cstdint>
#include <exception>
#include <functional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellSnapshotRefreshRuntimeServices
{
    ShellRefreshCoordinator& refreshCoordinator;
    ShellStartupCoordinator& startupCoordinator;
    ShellSnapshotState& snapshotState;
    std::wstring* stateRootPath = nullptr;
    std::wstring* managedModelsPath = nullptr;
    std::wstring* hrtfAssetsPath = nullptr;
    std::wstring* outputsPath = nullptr;
    std::wstring* logsPath = nullptr;
    uint32_t initialLibraryTrackCount = 0;
    uint32_t initialHistoryJobCount = 0;
    std::function<ShellViewSection()> currentSection;
    std::function<std::wstring()> selectedModelPath;
    std::function<std::wstring()> searchQuery;
    std::function<bool()> loadFullModelInventoryInSettings;
    std::function<ShellViewProjectionOptions()> currentProjectionOptions;
    std::function<void(std::wstring_view checkpoint, std::wstring_view details)> logStartupCheckpoint;
    std::function<void()> refreshSnapshotAsync;
    std::function<void()> reprojectSnapshotAsync;
    std::function<bool()> restartRefreshTimer;
    std::function<void(bool raiseStablePropertyChanges)> publishSnapshot;
    std::function<void()> ensureStartupQueuePump;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
    std::function<ShellSnapshotRefreshResult(
        ShellSnapshotRefreshRequest const& request)>
        loadSnapshot;
    std::function<ShellViewProjectedSnapshot(
        ShellDataSnapshot const& snapshot,
        ShellViewProjectionOptions const& projectionOptions)>
        reprojectSnapshot;
};

ShellSnapshotRefreshSchedulerContext BuildShellSnapshotRefreshSchedulerContext(
    ShellSnapshotRefreshRuntimeServices const& services);
ShellRefreshInteractionContext BuildShellRefreshInteractionContext(
    ShellSnapshotRefreshRuntimeServices const& services);
ShellSnapshotRefreshCommandContext BuildShellSnapshotRefreshCommandContext(
    ShellSnapshotRefreshRuntimeServices const& services);
} // namespace Stereo2Spatial
