#include "Shell/Library/LibraryQueueWorker.h"

#include "Infrastructure/TextUtilities.h"

#include <exception>
#include <stdexcept>

namespace Stereo2Spatial
{
std::wstring BuildLibraryQueueWorkerTerminalSummary(
    int const processedCount,
    int const failedCount)
{
    if (processedCount == 0)
    {
        return {};
    }

    if (failedCount == 0)
    {
        return L"Queue finished.";
    }

    return L"Queue finished with errors.";
}

ShellLibraryQueueWorkerStepResult ExecuteNextLibraryQueueWorkerStep(
    ShellLibraryQueueWorkerStepContext const& context)
{
    ShellLibraryQueueWorkerStepResult result;

    auto const takeNextQueuedJob =
        context.takeNextQueuedJob
            ? context.takeNextQueuedJob
            : TakeNextQueuedLibraryGenerationJobCallback(
                  [](std::wstring_view const stateRootPath)
                  {
                      return TakeNextQueuedLibraryGenerationJob(stateRootPath);
                  });
    auto const executeQueuedJob =
        context.executeQueuedJob
            ? context.executeQueuedJob
            : ExecuteQueuedLibraryGenerationJobCallback(
                  [](std::wstring_view const stateRootPath,
                     QueuedLibraryGenerationJob const& queuedJob,
                     std::string_view const preferredDevice,
                     uint32_t const visibleHistoryJobCount,
                     GenerationJobProgressCallback const& progressCallback,
                     PreparedGenerationExecutor const& preparedGenerationExecutor)
                  {
                      return ExecuteQueuedLibraryGenerationJob(
                          stateRootPath,
                          queuedJob,
                          preferredDevice,
                          visibleHistoryJobCount,
                          progressCallback,
                          preparedGenerationExecutor);
                  });

    try
    {
        result.queuedJob = takeNextQueuedJob(context.stateRootPath);
    }
    catch (std::exception const& error)
    {
        result.terminalSummary =
            L"Failed to start the next queued generation: " + ::Stereo2Spatial::ToWideMessage(error);
        return result;
    }
    catch (...)
    {
        result.terminalSummary = L"Failed to start the next queued generation.";
        return result;
    }

    if (!result.queuedJob.has_value())
    {
        result.queueEmpty = true;
        return result;
    }

    if (context.startedCallback)
    {
        context.startedCallback(result.queuedJob->queueJobId);
    }

    result.executionResult = executeQueuedJob(
        context.stateRootPath,
        *result.queuedJob,
        context.preferredDevice,
        context.visibleHistoryJobCount,
        [&](std::wstring_view const statusDetail)
        {
            if (context.progressCallback)
            {
                context.progressCallback(
                    result.queuedJob->queueJobId,
                    statusDetail);
            }
        },
        context.preparedGenerationExecutor);
    result.terminalSummary = result.executionResult.terminalSummary;
    return result;
}
} // namespace Stereo2Spatial
