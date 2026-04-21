#pragma once

#include "ShellStateDatabase.h"

namespace Stereo2Spatial::GenerationHistoryDatabase
{
using PreparedJob = Stereo2Spatial::PreparedGenerationJob;
using ActiveJobSnapshot = Stereo2Spatial::ActiveGenerationJobSnapshot;
using HistoryEntry = Stereo2Spatial::GenerationJobHistoryEntry;
using ExecutionUpdate = Stereo2Spatial::GenerationJobExecutionUpdate;

inline void EnsureDatabase(std::wstring_view stateRootPath)
{
    Stereo2Spatial::EnsureShellStateDatabase(stateRootPath);
}

inline int64_t InsertPreparedJob(
    std::wstring_view stateRootPath,
    PreparedJob const& job)
{
    return Stereo2Spatial::InsertPreparedGenerationJob(stateRootPath, job);
}

inline void MarkJobRunning(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail)
{
    Stereo2Spatial::MarkGenerationJobRunning(stateRootPath, jobId, statusDetail);
}

inline void UpdateJobProgress(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail)
{
    Stereo2Spatial::UpdateGenerationJobProgress(stateRootPath, jobId, statusDetail);
}

inline void CompleteJob(
    std::wstring_view stateRootPath,
    int64_t jobId,
    ExecutionUpdate const& update)
{
    Stereo2Spatial::CompleteGenerationJobCompleted(stateRootPath, jobId, update);
}

inline void FailJob(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view errorText)
{
    Stereo2Spatial::FailGenerationJob(stateRootPath, jobId, errorText);
}

inline int64_t StartQueuedJobExecution(
    std::wstring_view stateRootPath,
    PreparedJob const& job,
    std::wstring_view statusDetail)
{
    return Stereo2Spatial::StartQueuedGenerationJobExecution(
        stateRootPath,
        job,
        statusDetail);
}

inline void UpdateQueuedJobProgress(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t historyJobId,
    std::wstring_view statusDetail)
{
    Stereo2Spatial::UpdateQueuedGenerationJobExecutionProgress(
        stateRootPath,
        queueJobId,
        historyJobId,
        statusDetail);
}

inline void CompleteQueuedJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    ExecutionUpdate const& update)
{
    Stereo2Spatial::CompleteQueuedGenerationJobExecution(
        stateRootPath,
        queueJobId,
        trackId,
        historyJobId,
        update);
}

inline void FailQueuedJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view errorText)
{
    Stereo2Spatial::FailQueuedGenerationJobExecution(
        stateRootPath,
        queueJobId,
        trackId,
        historyJobId,
        errorText);
}

inline void CancelQueuedJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view statusDetail)
{
    Stereo2Spatial::CancelQueuedGenerationJobExecution(
        stateRootPath,
        queueJobId,
        trackId,
        historyJobId,
        statusDetail);
}

inline std::vector<ActiveJobSnapshot> LoadActiveJobs(std::wstring_view stateRootPath)
{
    return Stereo2Spatial::LoadActiveGenerationJobs(stateRootPath);
}

inline size_t CountHistory(std::wstring_view stateRootPath)
{
    return Stereo2Spatial::CountGenerationJobHistory(stateRootPath);
}

inline size_t CountHistoryMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery)
{
    return Stereo2Spatial::CountGenerationJobHistoryMatching(stateRootPath, searchQuery);
}

inline std::vector<HistoryEntry> LoadHistory(std::wstring_view stateRootPath)
{
    return Stereo2Spatial::LoadGenerationJobHistory(stateRootPath);
}

inline std::vector<HistoryEntry> LoadHistoryMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery)
{
    return Stereo2Spatial::LoadGenerationJobHistoryMatching(stateRootPath, searchQuery);
}

inline std::vector<HistoryEntry> LoadHistoryPage(
    std::wstring_view stateRootPath,
    uint32_t offset,
    uint32_t limit)
{
    return Stereo2Spatial::LoadGenerationJobHistoryPage(stateRootPath, offset, limit);
}

inline std::vector<HistoryEntry> LoadHistoryMatchingPage(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    uint32_t offset,
    uint32_t limit)
{
    return Stereo2Spatial::LoadGenerationJobHistoryMatchingPage(
        stateRootPath,
        searchQuery,
        offset,
        limit);
}

inline bool DeleteHistoryEntry(
    std::wstring_view stateRootPath,
    int64_t jobId)
{
    return Stereo2Spatial::DeleteGenerationJobHistoryEntry(stateRootPath, jobId);
}

inline size_t ClearHistory(std::wstring_view stateRootPath)
{
    return Stereo2Spatial::ClearGenerationJobHistory(stateRootPath);
}
} // namespace Stereo2Spatial::GenerationHistoryDatabase
