#include "Shell/Generation/GenerationWorkflow.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Data/GenerationHistoryDatabase.h"
#include "App/Recovery/InterruptedWorkloadRecovery.h"
#include "Infrastructure/TextUtilities.h"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>

#include <winrt/base.h>

namespace
{
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;

constexpr uint32_t kInitialHistoryJobPageSize = 120;
constexpr int kTerminalStatePersistenceMaxAttempts = 3;

std::wstring QueueJobDiagnosticsDetails(
    Stereo2Spatial::QueuedLibraryGenerationJob const& queuedJob,
    int64_t const historyJobId,
    std::wstring_view terminalState,
    int const attempt)
{
    return L"queue_job_id=" + std::to_wstring(queuedJob.queueJobId) +
           L"; queue_attempt=" + std::to_wstring(queuedJob.queueAttempt) +
           L"; track_id=" + std::to_wstring(queuedJob.trackId) +
           L"; history_job_id=" + std::to_wstring(historyJobId) +
           L"; terminal_state=" + std::wstring(terminalState) +
           L"; retry_attempt=" + std::to_wstring(attempt);
}

std::wstring BuildTerminalStatePersistenceFailureSummary(
    std::wstring_view terminalState,
    std::wstring_view detail = {})
{
    auto summary =
        L"Queued generation reached the '" + std::wstring(terminalState) +
        L"' state, but saving the final queue state failed. Queue processing was paused so the app can recover safely.";
    if (!detail.empty())
    {
        summary += L" ";
        summary += detail;
    }

    return summary;
}

template <typename TOperation>
bool PersistTerminalStateWithRetries(
    Stereo2Spatial::QueuedLibraryGenerationJob const& queuedJob,
    int64_t const historyJobId,
    std::wstring_view terminalState,
    TOperation&& operation,
    std::wstring& failureSummary)
{
    std::wstring lastError;
    for (int attempt = 1; attempt <= kTerminalStatePersistenceMaxAttempts; ++attempt)
    {
        try
        {
            operation();
            return true;
        }
        catch (std::exception const& error)
        {
            lastError = Stereo2Spatial::ToWideMessage(error);
            Stereo2Spatial::LogDiagnosticsException(
                L"queue.job_terminal_state_persist_failed",
                L"Persisting the queued generation terminal state failed.",
                error);
            Stereo2Spatial::LogDiagnosticsWarning(
                L"queue.job_terminal_state_persist_retry",
                L"Retrying terminal-state persistence for a queued generation job.",
                QueueJobDiagnosticsDetails(queuedJob, historyJobId, terminalState, attempt));
        }
        catch (...)
        {
            lastError = L"Unknown terminal-state persistence failure.";
            Stereo2Spatial::LogDiagnosticsUnknownException(
                L"queue.job_terminal_state_persist_failed",
                L"Persisting the queued generation terminal state failed.");
            Stereo2Spatial::LogDiagnosticsWarning(
                L"queue.job_terminal_state_persist_retry",
                L"Retrying terminal-state persistence for a queued generation job.",
                QueueJobDiagnosticsDetails(queuedJob, historyJobId, terminalState, attempt));
        }
    }

    Stereo2Spatial::LogDiagnosticsError(
        L"queue.job_terminal_state_persist_exhausted",
        L"Persisting the queued generation terminal state exhausted all retries.",
        QueueJobDiagnosticsDetails(
            queuedJob,
            historyJobId,
            terminalState,
            kTerminalStatePersistenceMaxAttempts) +
            L"; detail=" + lastError);
    failureSummary = BuildTerminalStatePersistenceFailureSummary(
        terminalState,
        lastError);
    return false;
}

void TryRefreshQueuedGenerationCollections(
    Stereo2Spatial::QueuedLibraryGenerationExecutionResult& result,
    std::wstring_view stateRootPath,
    int64_t trackId,
    uint32_t visibleHistoryJobCount)
{
    try
    {
        result.refreshedTrack = Stereo2Spatial::LoadLibraryTrack(
            stateRootPath,
            trackId);
        result.refreshedQueue = Stereo2Spatial::LoadLibraryGenerationQueue(stateRootPath);
        result.refreshedHistoryState = Stereo2Spatial::LoadHistoryJobsForShellView(
            stateRootPath,
            visibleHistoryJobCount);
        result.refreshedCollections = true;
    }
    catch (std::exception const& error)
    {
        Stereo2Spatial::LogDiagnosticsException(
            L"queue.job_refresh_failed",
            L"Refreshing shell projections after queued generation completed failed.",
            error);
    }
    catch (...)
    {
        Stereo2Spatial::LogDiagnosticsUnknownException(
            L"queue.job_refresh_failed",
            L"Refreshing shell projections after queued generation completed failed.");
    }
}
} // namespace

namespace Stereo2Spatial
{
uint32_t HistoryRefreshEntryCount(size_t const totalCount, uint32_t const visibleCount) noexcept
{
    if (totalCount == 0)
    {
        return 0;
    }

    auto const desiredVisibleCount = visibleCount == 0
                                         ? kInitialHistoryJobPageSize
                                         : std::max(visibleCount, kInitialHistoryJobPageSize);
    return static_cast<uint32_t>(std::min<size_t>(desiredVisibleCount, totalCount));
}

ShellHistoryRefreshState LoadHistoryJobsForShellView(
    std::wstring_view const stateRootPath,
    uint32_t const visibleCount)
{
    ShellHistoryRefreshState state;
    state.totalCount = HistoryDb::CountHistory(stateRootPath);

    auto const requestedEntryCount = HistoryRefreshEntryCount(
        state.totalCount,
        visibleCount);
    if (requestedEntryCount == 0)
    {
        state.fullyLoaded = true;
        return state;
    }

    state.entries = HistoryDb::LoadHistoryPage(
        stateRootPath,
        0,
        requestedEntryCount);
    state.fullyLoaded = state.entries.size() >= state.totalCount;
    return state;
}

QueuedLibraryGenerationExecutionResult ExecuteQueuedLibraryGenerationJob(
    std::wstring_view const stateRootPath,
    QueuedLibraryGenerationJob const& queuedJob,
    std::string_view const preferredDevice,
    uint32_t const visibleHistoryJobCount,
    GenerationJobProgressCallback const& progressCallback,
    PreparedGenerationExecutor const& preparedGenerationExecutor)
{
    QueuedLibraryGenerationExecutionResult result;
    auto const& executor = preparedGenerationExecutor;
    auto finishResult =
        [&]() -> QueuedLibraryGenerationExecutionResult
    {
        TryRefreshQueuedGenerationCollections(
            result,
            stateRootPath,
            queuedJob.trackId,
            visibleHistoryJobCount);
        return result;
    };

    int64_t historyJobId = 0;

    try
    {
        if (!executor)
        {
            throw std::runtime_error("A prepared generation executor is required.");
        }

        HistoryDb::PreparedJob job;
        job.sessionName = queuedJob.title;
        job.inputTitle = queuedJob.title;
        job.inputPath = queuedJob.sourcePath;
        job.modelTitle = queuedJob.modelTitle;
        job.modelPath = queuedJob.modelPath;
        job.modelProvenanceKind = queuedJob.modelProvenanceKind;
        job.modelProvenanceValue = queuedJob.modelProvenanceValue;
        job.hrtfTitle = queuedJob.hrtfTitle;
        job.hrtfPath = queuedJob.hrtfPath;
        job.outputRoot = queuedJob.outputRoot;
        job.preferredDevice = winrt::to_hstring(preferredDevice).c_str();
        job.inferenceSolver = queuedJob.inferenceSolver;
        job.inferenceSolverSteps = queuedJob.inferenceSolverSteps;
        job.samplingOrder = queuedJob.samplingOrder;
        job.mixStyle = queuedJob.mixStyle;
        job.mixStyleLabel = queuedJob.mixStyleLabel;
        job.generationSeed = queuedJob.generationSeed;
        job.queueJobId = queuedJob.queueJobId;
        job.queueAttempt = queuedJob.queueAttempt;
        job.regenerateSpatialArtifact = queuedJob.regenerateSpatialArtifact;
        job.writeBinauralArtifact = queuedJob.writeBinauralArtifact;
        job.deleteSpatialArtifactAfterBinaural = queuedJob.deleteSpatialArtifactAfterBinaural;

        historyJobId = HistoryDb::StartQueuedJobExecution(
            stateRootPath,
            job,
            L"Starting generation.");
        LogDiagnosticsInfo(
            L"queue.job_started",
            L"Queued library generation job started.",
            L"queue_job_id=" + std::to_wstring(queuedJob.queueJobId) +
                L"; queue_attempt=" + std::to_wstring(queuedJob.queueAttempt) +
                L"; track_id=" + std::to_wstring(queuedJob.trackId) +
                L"; title=" + queuedJob.title +
                L"; model=" + queuedJob.modelTitle);

        std::optional<ScopedActiveWorkloadBreadcrumb> activeWorkloadBreadcrumb;
        try
        {
            activeWorkloadBreadcrumb.emplace(
                stateRootPath,
                ActiveWorkloadBreadcrumb{
                    .workloadId = L"generation",
                    .kind = L"generation",
                    .driver = L"native",
                    .title = queuedJob.title,
                    .path = queuedJob.sourcePath,
                });
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"workload.breadcrumb_record",
                L"Recording an active generation breadcrumb failed.",
                error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"workload.breadcrumb_record",
                L"Recording an active generation breadcrumb failed.");
        }

        auto const update = executor(
            job,
            [&](std::wstring_view const statusDetail)
            {
                HistoryDb::UpdateQueuedJobProgress(
                    stateRootPath,
                    queuedJob.queueJobId,
                    historyJobId,
                    statusDetail);
                if (progressCallback)
                {
                    progressCallback(statusDetail);
                }
            },
            [stateRoot = std::wstring(stateRootPath),
             queueJobId = queuedJob.queueJobId,
             queueAttempt = queuedJob.queueAttempt]()
            {
                return IsLibraryGenerationJobCancellationRequested(
                    stateRoot,
                    queueJobId,
                    queueAttempt);
            });

        if (!PersistTerminalStateWithRetries(
                queuedJob,
                historyJobId,
                L"completed",
                [&]()
                {
                    HistoryDb::CompleteQueuedJobExecution(
                        stateRootPath,
                        queuedJob.queueJobId,
                        queuedJob.trackId,
                        historyJobId,
                        update);
                },
                result.terminalSummary))
        {
            result.failed = true;
            result.stopQueueProcessing = true;
            return finishResult();
        }

        result.completed = true;
        LogDiagnosticsInfo(
            L"queue.job_completed",
            L"Queued library generation job completed.",
            L"queue_job_id=" + std::to_wstring(queuedJob.queueJobId) +
                L"; queue_attempt=" + std::to_wstring(queuedJob.queueAttempt) +
                L"; track_id=" + std::to_wstring(queuedJob.trackId) +
                L"; title=" + queuedJob.title +
                L"; output_root=" + queuedJob.outputRoot);
        result.terminalSummary =
            L"Completed queued generation for '" + queuedJob.title + L"'.";
    }
    catch (GenerationCancelledException const& error)
    {
        auto const statusDetail = ToWideMessage(error);
        if (!PersistTerminalStateWithRetries(
                queuedJob,
                historyJobId,
                L"cancelled",
                [&]()
                {
                    HistoryDb::CancelQueuedJobExecution(
                        stateRootPath,
                        queuedJob.queueJobId,
                        queuedJob.trackId,
                        historyJobId,
                        statusDetail.empty()
                            ? std::wstring(L"Generation was cancelled before completion.")
                            : statusDetail);
                },
                result.terminalSummary))
        {
            result.failed = true;
            result.stopQueueProcessing = true;
            return finishResult();
        }

        result.cancelled = true;
        LogDiagnosticsInfo(
            L"queue.job_cancelled",
            L"Queued library generation job cancelled.",
            L"queue_job_id=" + std::to_wstring(queuedJob.queueJobId) +
                L"; queue_attempt=" + std::to_wstring(queuedJob.queueAttempt) +
                L"; track_id=" + std::to_wstring(queuedJob.trackId) +
                L"; title=" + queuedJob.title);
        result.terminalSummary =
            L"Cancelled queued generation for '" + queuedJob.title + L"'.";
    }
    catch (winrt::hresult_error const& error)
    {
        auto const errorMessage = error.message();
        auto const errorText = std::wstring(errorMessage.c_str(), errorMessage.size());
        if (!PersistTerminalStateWithRetries(
                queuedJob,
                historyJobId,
                L"failed",
                [&]()
                {
                    HistoryDb::FailQueuedJobExecution(
                        stateRootPath,
                        queuedJob.queueJobId,
                        queuedJob.trackId,
                        historyJobId,
                        errorText);
                },
                result.terminalSummary))
        {
            result.failed = true;
            result.stopQueueProcessing = true;
            return finishResult();
        }

        result.failed = true;
        LogDiagnosticsException(
            L"queue.job_failed",
            L"Queued library generation job failed.",
            error);
        result.terminalSummary = L"Queued generation failed: " + errorText;
    }
    catch (std::exception const& error)
    {
        auto const errorText = ToWideMessage(error);
        if (!PersistTerminalStateWithRetries(
                queuedJob,
                historyJobId,
                L"failed",
                [&]()
                {
                    HistoryDb::FailQueuedJobExecution(
                        stateRootPath,
                        queuedJob.queueJobId,
                        queuedJob.trackId,
                        historyJobId,
                        errorText);
                },
                result.terminalSummary))
        {
            result.failed = true;
            result.stopQueueProcessing = true;
            return finishResult();
        }

        result.failed = true;
        LogDiagnosticsException(
            L"queue.job_failed",
            L"Queued library generation job failed.",
            error);
        result.terminalSummary = L"Queued generation failed: " + errorText;
    }
    catch (...)
    {
        if (!PersistTerminalStateWithRetries(
                queuedJob,
                historyJobId,
                L"failed",
                [&]()
                {
                    HistoryDb::FailQueuedJobExecution(
                        stateRootPath,
                        queuedJob.queueJobId,
                        queuedJob.trackId,
                        historyJobId,
                        L"Unknown queued generation failure.");
                },
                result.terminalSummary))
        {
            result.failed = true;
            result.stopQueueProcessing = true;
            return finishResult();
        }

        result.failed = true;
        LogDiagnosticsUnknownException(
            L"queue.job_failed",
            L"Queued library generation job failed.");
        result.terminalSummary = L"Queued generation failed.";
    }
    return finishResult();
}
} // namespace Stereo2Spatial
