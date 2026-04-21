#pragma once

#include <functional>

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellListViewportInteractionState
{
    winrt::Windows::Foundation::IInspectable viewport{nullptr};
    winrt::event_token viewChangedToken{};
    bool viewChangedRegistered = false;
};

struct ShellCatalogViewportInteractionState
{
    ShellListViewportInteractionState libraryTracks;
    ShellListViewportInteractionState historyJobs;
};

struct ShellListViewportInteractionContext
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    bool queueThemeProbeOnContentLoaded = false;
    std::function<winrt::event_token(
        winrt::Windows::Foundation::IInspectable const& viewport,
        std::function<void()> const& onViewChanged)>
        registerViewChanged;
    std::function<void(
        winrt::Windows::Foundation::IInspectable const& viewport,
        winrt::event_token const& token)>
        unregisterViewChanged;
    std::function<void()> maybeLoadMore;
    std::function<void()> queueThemeVisualProbe;
};

void ExecuteListViewportLoadedInteraction(
    ShellListViewportInteractionState& state,
    ShellListViewportInteractionContext const& context,
    winrt::Windows::Foundation::IInspectable const& viewport);
void ExecuteListViewportUnloadedInteraction(
    ShellListViewportInteractionState& state,
    ShellListViewportInteractionContext const& context);
void ExecuteThemeProbeContentLoadedInteraction(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    bool queueThemeProbeOnContentLoaded,
    std::function<void()> const& queueThemeVisualProbe);
} // namespace Stereo2Spatial
