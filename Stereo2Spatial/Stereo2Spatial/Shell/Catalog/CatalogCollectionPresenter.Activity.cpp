#include "pch.h"
#include "Shell/Catalog/CatalogCollectionPresenter.h"

#include "Shell/Catalog/CatalogCollectionPresenter.Internal.h"
#include "Shell/Catalog/CatalogViewport.h"

#include <algorithm>

using namespace winrt;
using namespace Windows::Foundation;
using namespace ::Stereo2Spatial::Detail::ShellCatalogCollectionPresenter;

namespace
{
bool QueueSnapshotsContainJobId(
    std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const& libraryQueue,
    int64_t const queueJobId)
{
    return std::any_of(
        libraryQueue.begin(),
        libraryQueue.end(),
        [queueJobId](::Stereo2Spatial::LibraryQueueSnapshot const& snapshot)
        {
            return snapshot.queueJobId == queueJobId;
        });
}

bool MatchesHistoryJobSnapshot(
    winrt::Stereo2Spatial::HistoryJobItem const& item,
    ::Stereo2Spatial::HistoryJobSnapshot const& snapshot)
{
    return item &&
           item.HistoryJobId() == snapshot.jobId &&
           item.Title() == snapshot.title &&
           item.Summary() == snapshot.summary &&
           item.Status() == snapshot.status &&
           item.PathText() == snapshot.pathText &&
           item.ArtifactSummary() == snapshot.artifactSummary &&
           item.InferenceSummary() == snapshot.inferenceSummary;
}
} // namespace

namespace Stereo2Spatial
{
void ReconcileLibraryQueueCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryQueueSnapshot> const& libraryQueue)
{
    RequireVector(context.libraryQueue, "libraryQueue");

    auto const applyQueueItem =
        [](winrt::Stereo2Spatial::LibraryQueueItem const& queueItemView,
           LibraryQueueSnapshot const& queueItemSnapshot)
    {
        queueItemView.Summary(hstring{queueItemSnapshot.summary});
        queueItemView.Status(hstring{queueItemSnapshot.status});
        queueItemView.CanPrioritize(queueItemSnapshot.canPrioritize);
        queueItemView.CanCancel(queueItemSnapshot.canCancel);
        queueItemView.CanRetry(queueItemSnapshot.canRetry);
        queueItemView.CanRemove(queueItemSnapshot.canRemove);
    };

    auto const makeItem =
        [](LibraryQueueSnapshot const& queueItem) -> winrt::Stereo2Spatial::LibraryQueueItem
    {
        return make<winrt::Stereo2Spatial::implementation::LibraryQueueItem>(
            queueItem.queueJobId,
            hstring{queueItem.title},
            hstring{queueItem.summary},
            hstring{queueItem.status},
            hstring{queueItem.pathText},
            queueItem.canPrioritize,
            queueItem.canCancel,
            queueItem.canRetry,
            queueItem.canRemove);
    };

    // Remove completed or filtered jobs before reordering so surviving cards keep their
    // existing containers and animate upward instead of remounting.
    for (uint32_t index = context.libraryQueue.Size(); index > 0; --index)
    {
        auto const current = context.libraryQueue.GetAt(index - 1);
        if (current && QueueSnapshotsContainJobId(libraryQueue, current.QueueJobId()))
        {
            continue;
        }

        context.libraryQueue.RemoveAt(index - 1);
    }

    for (uint32_t desiredIndex = 0; desiredIndex < libraryQueue.size(); ++desiredIndex)
    {
        auto const& queueItem = libraryQueue[desiredIndex];

        if (desiredIndex < context.libraryQueue.Size())
        {
            auto const current = context.libraryQueue.GetAt(desiredIndex);
            if (current && current.QueueJobId() == queueItem.queueJobId)
            {
                applyQueueItem(current, queueItem);
                continue;
            }
        }

        uint32_t existingIndex = context.libraryQueue.Size();
        for (uint32_t searchIndex = desiredIndex + 1; searchIndex < context.libraryQueue.Size(); ++searchIndex)
        {
            auto const candidate = context.libraryQueue.GetAt(searchIndex);
            if (candidate && candidate.QueueJobId() == queueItem.queueJobId)
            {
                existingIndex = searchIndex;
                break;
            }
        }

        if (existingIndex < context.libraryQueue.Size())
        {
            auto const movedItem = context.libraryQueue.GetAt(existingIndex);
            context.libraryQueue.RemoveAt(existingIndex);
            context.libraryQueue.InsertAt(desiredIndex, movedItem);
            applyQueueItem(movedItem, queueItem);
            continue;
        }

        context.libraryQueue.InsertAt(desiredIndex, makeItem(queueItem));
    }
}

void ReconcileHistoryJobsCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<HistoryJobSnapshot> const& historyJobs,
    uint32_t const initialVisibleCount)
{
    RequireVector(context.historyJobs, "historyJobs");

    auto const desiredVisibleCount = ShellCatalogViewport::ResolveHistoryJobVisibleCount(
        historyJobs.size(),
        context.state.visibleHistoryJobCount,
        initialVisibleCount);
    context.state.visibleHistoryJobCount = desiredVisibleCount;

    auto const makeItem =
        [](HistoryJobSnapshot const& job) -> winrt::Stereo2Spatial::HistoryJobItem
    {
        return make<winrt::Stereo2Spatial::implementation::HistoryJobItem>(
            job.jobId,
            hstring{job.title},
            hstring{job.summary},
            hstring{job.status},
            hstring{job.pathText},
            hstring{job.artifactSummary},
            hstring{job.inferenceSummary});
    };

    ReconcileObservableItems<winrt::Stereo2Spatial::HistoryJobItem, int64_t>(
        context.historyJobs,
        desiredVisibleCount,
        [&](uint32_t const index) -> auto const&
        {
            return historyJobs[index];
        },
        [](winrt::Stereo2Spatial::HistoryJobItem const& item, uint32_t const index)
        {
            return item
                       ? item.HistoryJobId()
                       : -1 - static_cast<int64_t>(index);
        },
        [&](uint32_t const index)
        {
            return historyJobs[index].jobId;
        },
        makeItem,
        [&](uint32_t const desiredIndex,
            winrt::Stereo2Spatial::HistoryJobItem const& current,
            HistoryJobSnapshot const& job)
        {
            if (!MatchesHistoryJobSnapshot(current, job))
            {
                context.historyJobs.SetAt(desiredIndex, makeItem(job));
            }
        });
}
} // namespace Stereo2Spatial
