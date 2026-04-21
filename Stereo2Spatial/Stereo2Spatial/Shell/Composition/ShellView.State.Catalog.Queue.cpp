#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogProjectionCommands.h"

using namespace winrt;

namespace
{
[[nodiscard]] winrt::Stereo2Spatial::LibraryQueueItem FindLibraryQueueItem(
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> const& libraryQueue,
    int64_t const queueJobId)
{
    for (auto const& queueItem : libraryQueue)
    {
        if (queueItem && queueItem.QueueJobId() == queueJobId)
        {
            return queueItem;
        }
    }

    return nullptr;
}

[[nodiscard]] ::Stereo2Spatial::ShellSnapshotProjectionUpdateResult UpdateLatestLibraryQueueItemState(
    ::Stereo2Spatial::ShellSnapshotState& snapshotState,
    std::wstring_view const searchQuery,
    int64_t const queueJobId,
    std::wstring_view const summary,
    std::wstring_view const status,
    bool const canPrioritize,
    bool const canCancel,
    bool const canRetry,
    bool const canRemove)
{
    return snapshotState.UpdateLibraryQueueItemState(
        queueJobId,
        summary,
        status,
        canPrioritize,
        canCancel,
        canRetry,
        canRemove,
        searchQuery);
}

[[nodiscard]] ::Stereo2Spatial::ShellSnapshotProjectionUpdateResult UpdateLatestLibraryQueueItemSummary(
    ::Stereo2Spatial::ShellSnapshotState& snapshotState,
    std::wstring_view const searchQuery,
    int64_t const queueJobId,
    std::wstring_view const summary)
{
    return snapshotState.UpdateLibraryQueueItemSummary(
        queueJobId,
        summary,
        searchQuery);
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::SetLibraryQueueItemState(
    int64_t queueJobId,
    std::wstring_view summary,
    std::wstring_view status,
    bool canPrioritize,
    bool canCancel,
    bool canRetry,
    bool canRemove)
{
    auto const queueItem = ::FindLibraryQueueItem(m_catalogDomainState.libraryQueue, queueJobId);
    if (!queueItem)
    {
        auto const updateResult = ::UpdateLatestLibraryQueueItemState(
            m_catalogDomainState.snapshotState,
            m_catalogDomainState.searchQuery,
            queueJobId,
            summary,
            status,
            canPrioritize,
            canCancel,
            canRetry,
            canRemove);
        if (updateResult == ::Stereo2Spatial::ShellSnapshotProjectionUpdateResult::RequiresRefresh)
        {
            ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(
                BuildCatalogProjectionCommandContext());
        }
        return;
    }

    auto const updateResult = ::UpdateLatestLibraryQueueItemState(
        m_catalogDomainState.snapshotState,
        m_catalogDomainState.searchQuery,
        queueJobId,
        summary,
        status,
        canPrioritize,
        canCancel,
        canRetry,
        canRemove);
    if (updateResult == ::Stereo2Spatial::ShellSnapshotProjectionUpdateResult::RequiresRefresh)
    {
        ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(
            BuildCatalogProjectionCommandContext());
        return;
    }

    queueItem.Summary(hstring{summary});
    queueItem.Status(hstring{status});
    queueItem.CanPrioritize(canPrioritize);
    queueItem.CanCancel(canCancel);
    queueItem.CanRetry(canRetry);
    queueItem.CanRemove(canRemove);
}

void ShellView::UpdateLibraryQueueItemSummary(int64_t queueJobId, std::wstring_view summary)
{
    auto const updateResult = ::UpdateLatestLibraryQueueItemSummary(
        m_catalogDomainState.snapshotState,
        m_catalogDomainState.searchQuery,
        queueJobId,
        summary);
    if (updateResult == ::Stereo2Spatial::ShellSnapshotProjectionUpdateResult::RequiresRefresh)
    {
        ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(
            BuildCatalogProjectionCommandContext());
        return;
    }

    auto const queueItem = ::FindLibraryQueueItem(m_catalogDomainState.libraryQueue, queueJobId);
    if (!queueItem)
    {
        return;
    }

    queueItem.Summary(hstring{summary});
}
} // namespace winrt::Stereo2Spatial::implementation
