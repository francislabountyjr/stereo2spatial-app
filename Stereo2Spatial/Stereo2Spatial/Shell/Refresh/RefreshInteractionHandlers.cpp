#include "pch.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

namespace
{
bool TryRestartRefreshTimer(
    ::Stereo2Spatial::ShellRefreshInteractionContext const& context)
{
    if (!context.restartRefreshTimer)
    {
        return false;
    }

    return context.restartRefreshTimer();
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteScheduleQueuedRefreshInteraction(
    ShellRefreshInteractionContext const& context)
{
    if (TryRestartRefreshTimer(context))
    {
        return;
    }

    ExecuteStartQueuedRefreshInteraction(context);
}

void ExecuteStartQueuedRefreshInteraction(
    ShellRefreshInteractionContext const& context)
{
    if (!context.buildRefreshSchedulerContext)
    {
        return;
    }

    StartQueuedShellRefresh(
        context.buildRefreshSchedulerContext());
}

void ExecuteQueueRefreshWorkInteraction(
    ShellRefreshInteractionContext const& context,
    bool const requiresReload)
{
    if (!context.buildRefreshSchedulerContext)
    {
        return;
    }

    QueueShellRefreshWork(
        context.buildRefreshSchedulerContext(),
        requiresReload);
}

void ExecuteQueueRefreshInteraction(
    ShellRefreshInteractionContext const& context,
    winrt::hstring const& summary)
{
    if (!summary.empty() && context.updateActionSummary)
    {
        context.updateActionSummary(summary);
    }

    ExecuteQueueRefreshWorkInteraction(context, true);
}

void ExecuteQueueProjectionRefreshInteraction(
    ShellRefreshInteractionContext const& context)
{
    ExecuteQueueRefreshWorkInteraction(context, false);
}
} // namespace Stereo2Spatial
