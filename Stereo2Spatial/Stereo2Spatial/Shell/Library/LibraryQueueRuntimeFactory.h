#pragma once

#include "Shell/Generation/GenerationWorkflow.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

#include <functional>
#include <memory>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace Stereo2Spatial
{
struct ShellLibraryQueueRuntimeServices
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::shared_ptr<ShellProgressInteractionState> progressState;
    ShellProgressInteractionContext progressContext;
    std::function<void(
        int64_t queueJobId,
        std::wstring_view summary,
        std::wstring_view status,
        bool canPrioritize,
        bool canCancel,
        bool canRetry,
        bool canRemove)>
        setLibraryQueueItemState;
    bool simulateGenerationForAutomation = false;
    std::function<PreparedGenerationExecutor()> livePreparedGenerationExecutorFactory;
    std::function<PreparedGenerationExecutor()> simulatedPreparedGenerationExecutorFactory;
    std::function<bool()> queueCompletionNotificationsEnabled;
    std::function<void(
        bool notificationsEnabled,
        int processedCount,
        int completedCount,
        int failedCount)>
        executeQueueFinishedNotification;
};

struct ShellLibraryQueueRuntime
{
    std::function<void(int64_t queueJobId)> startedQueueJob;
    std::function<void(int64_t queueJobId, std::wstring_view statusDetail)> reportQueueJobProgress;
    std::function<void(int64_t queueJobId)> clearQueueJobProgress;
    std::function<PreparedGenerationExecutor()> makePreparedGenerationExecutor;
    std::function<void(
        int processedCount,
        int completedCount,
        int failedCount)>
        executeQueueFinishedNotification;
};

ShellLibraryQueueRuntime BuildShellLibraryQueueRuntime(
    ShellLibraryQueueRuntimeServices const& services);
} // namespace Stereo2Spatial
