#include "Shell/Catalog/ShellViewProjection.Internal.h"

namespace Stereo2Spatial::Detail::ShellViewProjection
{
std::vector<LibraryQueueSnapshot> BuildProjectedLibraryQueueCore(
    std::vector<LibraryQueueSnapshot> const& libraryQueue,
    std::wstring_view const searchQuery)
{
    if (searchQuery.empty())
    {
        return libraryQueue;
    }

    std::vector<LibraryQueueSnapshot> projectedQueue;
    projectedQueue.reserve(libraryQueue.size());
    for (auto const& queueItem : libraryQueue)
    {
        if (MatchesProjectedSearch(
                searchQuery,
                {queueItem.title, queueItem.summary, queueItem.status, queueItem.pathText}))
        {
            projectedQueue.push_back(queueItem);
        }
    }

    return projectedQueue;
}

std::vector<HistoryJobSnapshot> BuildProjectedHistoryJobsCore(
    std::vector<HistoryJobSnapshot> const& historyJobs,
    std::wstring_view const searchQuery)
{
    if (searchQuery.empty())
    {
        return historyJobs;
    }

    std::vector<HistoryJobSnapshot> projectedHistory;
    projectedHistory.reserve(historyJobs.size());
    for (auto const& job : historyJobs)
    {
        if (MatchesProjectedSearch(
                searchQuery,
                {job.title, job.summary, job.pathText, job.artifactSummary, job.inferenceSummary, job.status}))
        {
            projectedHistory.push_back(job);
        }
    }

    return projectedHistory;
}
} // namespace Stereo2Spatial::Detail::ShellViewProjection

namespace Stereo2Spatial
{
std::vector<LibraryQueueSnapshot> BuildProjectedLibraryQueue(
    std::vector<LibraryQueueSnapshot> const& libraryQueue,
    std::wstring_view const searchQuery)
{
    return Detail::ShellViewProjection::BuildProjectedLibraryQueueCore(
        libraryQueue,
        NormalizeShellSearchText(searchQuery));
}

std::vector<HistoryJobSnapshot> BuildProjectedHistoryJobs(
    std::vector<HistoryJobSnapshot> const& historyJobs,
    std::wstring_view const searchQuery)
{
    return Detail::ShellViewProjection::BuildProjectedHistoryJobsCore(
        historyJobs,
        NormalizeShellSearchText(searchQuery));
}
} // namespace Stereo2Spatial
