#pragma once

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
struct ShellViewLifecycleInteractionState
{
    bool deferredStartupLoadedHandlerRegistered = false;
    bool deferredStartupLoadedHandled = false;
    bool teardownCompleted = false;
};

struct ShellViewLifecycleState
{
    void* windowHandle = nullptr;
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer actionSummaryTimer{nullptr};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer refreshTimer{nullptr};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer progressFlushTimer{nullptr};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer playbackSeekTimer{nullptr};
    winrt::event_token loadedToken{};
    bool disableQueueWorkerForAutomation = false;
    bool simulatePlaybackForAutomation = false;
    bool simulateGenerationForAutomation = false;
    ShellViewLifecycleInteractionState interactionState;
};
} // namespace Stereo2Spatial
