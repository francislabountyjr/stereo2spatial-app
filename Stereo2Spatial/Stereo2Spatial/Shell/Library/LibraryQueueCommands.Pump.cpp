#include "pch.h"
#include "Shell/Library/LibraryQueueCommands.h"

#include "Shell/Library/LibraryQueueCommands.Internal.h"

using namespace winrt;
using namespace Windows::Foundation;

using Stereo2Spatial::Detail::LibraryQueueCommands::BuildPreparedGenerationExecutor;
using Stereo2Spatial::Detail::LibraryQueueCommands::ExecuteLibraryQueueWorkerStep;
using Stereo2Spatial::Detail::LibraryQueueCommands::GenerationDevicePreference;

namespace Stereo2Spatial
{
IAsyncAction ExecutePumpLibraryGenerationQueueCommandAsync(
    ShellLibraryQueueCommandContext context,
    ShellLibraryQueueOperationAccess operationAccess)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    hstring terminalSummary;
    bool unexpectedFailure = false;
    int processedCount = 0;
    int completedCount = 0;
    int failedCount = 0;
    try
    {
        if (context.queueWorkerAutomationDisabled &&
            context.queueWorkerAutomationDisabled())
        {
            co_return;
        }

        if (operationAccess.workerInFlight &&
            operationAccess.workerInFlight())
        {
            co_return;
        }

        operationAccess.setWorkerInFlight(true);

        while (true)
        {
            auto const preferredDevice = GenerationDevicePreference(
                context.preferGpuEnabled && context.preferGpuEnabled());
            auto const historySearchActive = context.historySearchActive &&
                                             context.historySearchActive();
            auto const visibleHistoryJobCount = context.visibleHistoryJobCount
                                                    ? context.visibleHistoryJobCount()
                                                    : 0U;

            onUiThread = false;
            co_await winrt::resume_background();
            auto stepResult = ExecuteLibraryQueueWorkerStep(
                context,
                ShellLibraryQueueWorkerStepContext{
                    .stateRootPath = context.stateRootPath,
                    .preferredDevice = preferredDevice,
                    .visibleHistoryJobCount = visibleHistoryJobCount,
                    .preparedGenerationExecutor = BuildPreparedGenerationExecutor(context),
                    .startedCallback = context.startedQueueJob,
                    .progressCallback = context.reportQueueJobProgress,
                });

            if (!stepResult.queuedJob.has_value())
            {
                terminalSummary = hstring{
                    stepResult.queueEmpty
                        ? BuildLibraryQueueWorkerTerminalSummary(
                              processedCount,
                              failedCount)
                        : stepResult.terminalSummary};
                break;
            }

            ++processedCount;
            auto const queueJobId = stepResult.queuedJob->queueJobId;
            auto executionResult = std::move(stepResult.executionResult);

            if (executionResult.completed)
            {
                ++completedCount;
            }
            else if (executionResult.failed)
            {
                ++failedCount;
            }

            terminalSummary = hstring{executionResult.terminalSummary};

            co_await ui;
            onUiThread = true;
            if (context.clearQueueJobProgress)
            {
                context.clearQueueJobProgress(queueJobId);
            }

            if (executionResult.refreshedTrack.has_value())
            {
                if (context.upsertLatestLibraryTrackSnapshot)
                {
                    context.upsertLatestLibraryTrackSnapshot(*executionResult.refreshedTrack);
                }
                if (context.applyProjectedLibraryTrackUpdate)
                {
                    context.applyProjectedLibraryTrackUpdate(*executionResult.refreshedTrack);
                }
            }
            if (executionResult.refreshedCollections)
            {
                if (context.replaceLatestLibraryQueue)
                {
                    context.replaceLatestLibraryQueue(std::move(executionResult.refreshedQueue));
                }
                if (context.refreshProjectedLibraryQueueView)
                {
                    context.refreshProjectedLibraryQueueView();
                }
                if (historySearchActive ==
                        (context.historySearchActive && context.historySearchActive()) &&
                    visibleHistoryJobCount ==
                        (context.visibleHistoryJobCount ? context.visibleHistoryJobCount() : 0U))
                {
                    if (context.replaceLatestHistoryJobs &&
                        context.convertHistoryJobEntries)
                    {
                        context.replaceLatestHistoryJobs(
                            context.convertHistoryJobEntries(executionResult.refreshedHistoryState.entries),
                            executionResult.refreshedHistoryState.totalCount,
                            executionResult.refreshedHistoryState.fullyLoaded);
                    }
                    if (context.refreshProjectedHistoryJobsView)
                    {
                        context.refreshProjectedHistoryJobsView();
                    }
                }
                else if (context.queueRefresh)
                {
                    context.queueRefresh(L"");
                }
            }
            if (!terminalSummary.empty())
            {
                context.updateActionSummary(terminalSummary);
            }
            if (context.refreshNativeModelResidencyState)
            {
                context.refreshNativeModelResidencyState();
            }
            if (executionResult.stopQueueProcessing)
            {
                break;
            }
        }
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (!onUiThread)
    {
        co_await ui;
    }
    unexpectedFailure = unexpectedError != nullptr;
    if (unexpectedError != nullptr && context.reportUnexpectedAsyncFailure)
    {
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"queue.worker_async",
            L"Library generation queue worker failed unexpectedly.",
            L"Library generation queue processing stopped unexpectedly.");
    }
    operationAccess.setWorkerInFlight(false);
    if (context.refreshNativeModelResidencyState)
    {
        context.refreshNativeModelResidencyState();
    }
    if (!terminalSummary.empty() && !unexpectedFailure)
    {
        context.updateActionSummary(terminalSummary);
    }
    LogDiagnosticsInfo(
        L"queue.worker_finished",
        L"Library generation queue worker finished.",
        L"processed=" + std::to_wstring(processedCount) +
            L"; completed=" + std::to_wstring(completedCount) +
            L"; failed=" + std::to_wstring(failedCount));
    if (context.executeQueueFinishedNotification)
    {
        context.executeQueueFinishedNotification(
            processedCount,
            completedCount,
            failedCount);
    }
}
} // namespace Stereo2Spatial
