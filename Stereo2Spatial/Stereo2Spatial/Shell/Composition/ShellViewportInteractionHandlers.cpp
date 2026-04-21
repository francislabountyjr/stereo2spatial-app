#include "pch.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

namespace
{
void RunOnDispatcherOrInline(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher)
    {
        if (dispatcher.TryEnqueue([action]()
                                  { action(); }))
        {
            return;
        }
    }

    action();
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteListViewportLoadedInteraction(
    ShellListViewportInteractionState& state,
    ShellListViewportInteractionContext const& context,
    winrt::Windows::Foundation::IInspectable const& viewport)
{
    if (!viewport)
    {
        return;
    }

    auto const viewportChanged = !state.viewChangedRegistered || state.viewport != viewport;
    if (viewportChanged)
    {
        ExecuteListViewportUnloadedInteraction(state, context);
        state.viewport = viewport;

        if (context.registerViewChanged)
        {
            state.viewChangedToken = context.registerViewChanged(
                viewport,
                [maybeLoadMore = context.maybeLoadMore]()
                {
                    if (maybeLoadMore)
                    {
                        maybeLoadMore();
                    }
                });
            state.viewChangedRegistered = true;
        }
    }

    RunOnDispatcherOrInline(
        context.dispatcher,
        [maybeLoadMore = context.maybeLoadMore,
         queueThemeProbe = context.queueThemeVisualProbe,
         queueThemeProbeOnContentLoaded = context.queueThemeProbeOnContentLoaded]()
        {
            if (maybeLoadMore)
            {
                maybeLoadMore();
            }
            if (queueThemeProbeOnContentLoaded && queueThemeProbe)
            {
                queueThemeProbe();
            }
        });
}

void ExecuteListViewportUnloadedInteraction(
    ShellListViewportInteractionState& state,
    ShellListViewportInteractionContext const& context)
{
    if (state.viewChangedRegistered && state.viewport && context.unregisterViewChanged)
    {
        context.unregisterViewChanged(state.viewport, state.viewChangedToken);
    }

    state.viewport = nullptr;
    state.viewChangedToken = {};
    state.viewChangedRegistered = false;
}

void ExecuteThemeProbeContentLoadedInteraction(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    bool const queueThemeProbeOnContentLoaded,
    std::function<void()> const& queueThemeVisualProbe)
{
    RunOnDispatcherOrInline(
        dispatcher,
        [queueThemeProbeOnContentLoaded, queueThemeVisualProbe]()
        {
            if (queueThemeProbeOnContentLoaded && queueThemeVisualProbe)
            {
                queueThemeVisualProbe();
            }
        });
}
} // namespace Stereo2Spatial
