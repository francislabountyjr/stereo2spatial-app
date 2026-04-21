#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "Shell/Generation/GenerationWorkflow.h"

namespace Stereo2Spatial
{
using TakeNextQueuedLibraryGenerationJobCallback =
    std::function<std::optional<QueuedLibraryGenerationJob>(std::wstring_view)>;
using ExecuteQueuedLibraryGenerationJobCallback =
    std::function<QueuedLibraryGenerationExecutionResult(
        std::wstring_view,
        QueuedLibraryGenerationJob const&,
        std::string_view,
        uint32_t,
        GenerationJobProgressCallback const&,
        PreparedGenerationExecutor const&)>;

struct ShellLibraryQueueWorkerStepContext
{
    std::wstring stateRootPath;
    std::string preferredDevice;
    uint32_t visibleHistoryJobCount = 0;
    PreparedGenerationExecutor preparedGenerationExecutor;
    TakeNextQueuedLibraryGenerationJobCallback takeNextQueuedJob;
    ExecuteQueuedLibraryGenerationJobCallback executeQueuedJob;
    std::function<void(int64_t queueJobId)> startedCallback;
    std::function<void(int64_t queueJobId, std::wstring_view statusDetail)> progressCallback;
};

struct ShellLibraryQueueWorkerStepResult
{
    bool queueEmpty = false;
    std::wstring terminalSummary;
    std::optional<QueuedLibraryGenerationJob> queuedJob;
    QueuedLibraryGenerationExecutionResult executionResult;
};

[[nodiscard]] std::wstring BuildLibraryQueueWorkerTerminalSummary(
    int processedCount,
    int failedCount);
ShellLibraryQueueWorkerStepResult ExecuteNextLibraryQueueWorkerStep(
    ShellLibraryQueueWorkerStepContext const& context);
} // namespace Stereo2Spatial
