#pragma once

#include "Shell/Snapshot/SnapshotRefreshCommands.h"

#include <functional>

namespace Stereo2Spatial
{
struct ShellRefreshInteractionContext
{
    std::function<ShellSnapshotRefreshSchedulerContext()> buildRefreshSchedulerContext;
    std::function<bool()> restartRefreshTimer;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
};

void ExecuteScheduleQueuedRefreshInteraction(
    ShellRefreshInteractionContext const& context);
void ExecuteStartQueuedRefreshInteraction(
    ShellRefreshInteractionContext const& context);
void ExecuteQueueRefreshWorkInteraction(
    ShellRefreshInteractionContext const& context,
    bool requiresReload);
void ExecuteQueueRefreshInteraction(
    ShellRefreshInteractionContext const& context,
    winrt::hstring const& summary);
void ExecuteQueueProjectionRefreshInteraction(
    ShellRefreshInteractionContext const& context);
} // namespace Stereo2Spatial
