#pragma once

#include "Shell/Composition/ShellViewLifecycleState.h"

#include <functional>

namespace Stereo2Spatial
{
struct ShellViewLifecycleTeardownContext
{
    std::function<void()> unregisterDeferredStartupLoadedHandler;
    std::function<void()> stopActionSummaryTimer;
    std::function<void()> stopRefreshTimer;
    std::function<void()> stopProgressFlushTimer;
    std::function<void()> stopPlaybackSeekTimer;
    std::function<void()> releaseViewportInteractions;
    std::function<void()> releaseSystemMediaTransportBridge;
};

void MarkDeferredStartupLoadedHandlerRegistered(
    ShellViewLifecycleInteractionState& state) noexcept;
void ExecuteDeferredStartupLoadedInteraction(
    ShellViewLifecycleInteractionState& state,
    std::function<void()> const& unregisterDeferredStartupLoadedHandler,
    std::function<void()> const& scheduleDeferredStartup);
void ExecuteShellViewLifecycleTeardown(
    ShellViewLifecycleInteractionState& state,
    ShellViewLifecycleTeardownContext const& context);
} // namespace Stereo2Spatial
