#include "pch.h"
#include "Shell/Composition/ShellViewLifecycleHandlers.h"

namespace
{
void RunIfPresent(std::function<void()> const& action)
{
    if (action)
    {
        action();
    }
}
} // namespace

namespace Stereo2Spatial
{
void MarkDeferredStartupLoadedHandlerRegistered(
    ShellViewLifecycleInteractionState& state) noexcept
{
    state.deferredStartupLoadedHandlerRegistered = true;
}

void ExecuteDeferredStartupLoadedInteraction(
    ShellViewLifecycleInteractionState& state,
    std::function<void()> const& unregisterDeferredStartupLoadedHandler,
    std::function<void()> const& scheduleDeferredStartup)
{
    if (state.teardownCompleted)
    {
        return;
    }

    if (state.deferredStartupLoadedHandlerRegistered)
    {
        RunIfPresent(unregisterDeferredStartupLoadedHandler);
        state.deferredStartupLoadedHandlerRegistered = false;
    }

    if (state.deferredStartupLoadedHandled)
    {
        return;
    }

    state.deferredStartupLoadedHandled = true;
    RunIfPresent(scheduleDeferredStartup);
}

void ExecuteShellViewLifecycleTeardown(
    ShellViewLifecycleInteractionState& state,
    ShellViewLifecycleTeardownContext const& context)
{
    if (state.teardownCompleted)
    {
        return;
    }

    state.teardownCompleted = true;

    if (state.deferredStartupLoadedHandlerRegistered)
    {
        RunIfPresent(context.unregisterDeferredStartupLoadedHandler);
        state.deferredStartupLoadedHandlerRegistered = false;
    }

    RunIfPresent(context.stopActionSummaryTimer);
    RunIfPresent(context.stopRefreshTimer);
    RunIfPresent(context.stopProgressFlushTimer);
    RunIfPresent(context.stopPlaybackSeekTimer);
    RunIfPresent(context.releaseViewportInteractions);
    RunIfPresent(context.releaseSystemMediaTransportBridge);
}
} // namespace Stereo2Spatial
