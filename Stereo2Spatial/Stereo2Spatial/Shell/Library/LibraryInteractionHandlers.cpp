#include "pch.h"
#include "Shell/Library/LibraryInteractionHandlers.h"

#include "Shell/Catalog/Models/HistoryJobItem.h"
#include "Shell/Catalog/Models/LibraryQueueItem.h"
#include "Shell/Catalog/Models/LibraryRootItem.h"
#include "Shell/Catalog/Models/LibraryTrackItem.h"

#include <algorithm>
#include <limits>

#include <winrt/Microsoft.UI.Xaml.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Windows::Foundation;

namespace
{
template <typename T>
T ResolveActionSenderItem(winrt::Windows::Foundation::IInspectable const& sender)
{
    auto const element = sender.try_as<FrameworkElement>();
    if (!element)
    {
        return nullptr;
    }

    if (auto const item = element.DataContext().try_as<T>())
    {
        return item;
    }

    return element.Tag().try_as<T>();
}

uint32_t SaturatingVisibleCount(size_t const desiredCount)
{
    return static_cast<uint32_t>(std::min(
        desiredCount,
        static_cast<size_t>(std::numeric_limits<uint32_t>::max())));
}
} // namespace

namespace Stereo2Spatial
{
std::optional<int64_t> TryResolveLibraryTrackActionTrackId(
    winrt::Windows::Foundation::IInspectable const& sender)
{
    auto const track = ResolveActionSenderItem<winrt::Stereo2Spatial::LibraryTrackItem>(sender);
    if (!track)
    {
        return std::nullopt;
    }

    return track.TrackId();
}

std::optional<ShellLibraryRootActionTarget> TryResolveLibraryRootActionTarget(
    winrt::Windows::Foundation::IInspectable const& sender)
{
    auto const root = ResolveActionSenderItem<winrt::Stereo2Spatial::LibraryRootItem>(sender);
    if (!root)
    {
        return std::nullopt;
    }

    return ShellLibraryRootActionTarget{
        .rootPath = std::wstring(root.PathText()),
        .displayName = std::wstring(root.Title()),
    };
}

std::optional<int64_t> TryResolveLibraryQueueJobActionId(
    winrt::Windows::Foundation::IInspectable const& sender)
{
    auto const queueItem = ResolveActionSenderItem<winrt::Stereo2Spatial::LibraryQueueItem>(sender);
    if (!queueItem)
    {
        return std::nullopt;
    }

    return queueItem.QueueJobId();
}

std::optional<ShellHistoryJobActionTarget> TryResolveHistoryJobActionTarget(
    winrt::Windows::Foundation::IInspectable const& sender)
{
    auto const historyJob = ResolveActionSenderItem<winrt::Stereo2Spatial::HistoryJobItem>(sender);
    if (!historyJob)
    {
        return std::nullopt;
    }

    return ShellHistoryJobActionTarget{
        .historyJobId = historyJob.HistoryJobId(),
        .title = std::wstring(historyJob.Title()),
    };
}

IAsyncAction ExecuteSelectAllLibraryTracksInteractionAsync(
    ShellLibraryInteractionContext context)
{
    std::exception_ptr unexpectedError;
    try
    {
        if (context.hasLibraryTracks && !context.hasLibraryTracks())
        {
            co_return;
        }

        if (context.ensureLibraryTracksLoadedAsync &&
            context.latestLibraryTrackTotalCount &&
            context.librarySearchActive &&
            !context.librarySearchActive())
        {
            co_await context.ensureLibraryTracksLoadedAsync(
                SaturatingVisibleCount(context.latestLibraryTrackTotalCount()));
        }

        if (context.ensureLibraryTrackVisibleCount &&
            context.totalProjectedLibraryTrackCount)
        {
            context.ensureLibraryTrackVisibleCount(
                SaturatingVisibleCount(context.totalProjectedLibraryTrackCount()));
        }

        auto const selectionResult = context.selectAllVisibleLibraryTracks
                                         ? context.selectAllVisibleLibraryTracks()
                                         : ShellLibraryTrackBulkSelectionResult{};
        if (selectionResult.selectionApplied &&
            context.updateActionSummary)
        {
            context.updateActionSummary(L"Selected every visible library track.");
        }
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr &&
        context.reportUnexpectedAsyncFailure)
    {
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"library.select_all_async",
            L"Selecting all visible library tracks failed unexpectedly.",
            L"Couldn't select every visible library track.");
    }
}

void ExecuteClearLibraryTrackSelectionInteraction(
    ShellLibraryInteractionContext const& context)
{
    if (context.clearLibraryTrackSelection)
    {
        context.clearLibraryTrackSelection();
    }

    if (context.updateActionSummary)
    {
        context.updateActionSummary(L"Cleared the library bulk selection.");
    }
}

void ExecuteQueueLibraryTrackInteraction(
    ShellLibraryInteractionContext const& context,
    int64_t const trackId)
{
    if (context.queueLibraryTrackGeneration)
    {
        context.queueLibraryTrackGeneration(trackId);
    }
}

IAsyncAction ExecuteQueueLibraryTrackWithGenerationSettingsInteractionAsync(
    ShellLibraryInteractionContext const& context,
    int64_t const trackId)
{
    if (trackId > 0 && context.queueLibraryTrackGenerationWithOverrides)
    {
        co_await context.queueLibraryTrackGenerationWithOverrides(trackId);
    }
}

void ExecuteRemoveLibraryRootInteraction(
    ShellLibraryInteractionContext const& context,
    std::optional<ShellLibraryRootActionTarget> const& target)
{
    if (!target)
    {
        if (context.updateActionSummary)
        {
            context.updateActionSummary(
                L"The selected library folder could not be resolved.");
        }
        return;
    }

    if (context.removeLibraryRoot)
    {
        context.removeLibraryRoot(target->rootPath, target->displayName);
    }
}

void ExecuteQueueSelectedLibraryTracksInteraction(
    ShellLibraryInteractionContext const& context)
{
    if (context.queueSelectedLibraryTracks)
    {
        context.queueSelectedLibraryTracks();
    }
}

IAsyncAction ExecuteQueueSelectedLibraryTracksWithGenerationSettingsInteractionAsync(
    ShellLibraryInteractionContext const& context)
{
    if (context.queueSelectedLibraryTracksWithOverrides)
    {
        co_await context.queueSelectedLibraryTracksWithOverrides();
    }
}

void ExecuteDeleteSelectedSpatialArtifactsInteraction(
    ShellLibraryInteractionContext const& context)
{
    if (context.deleteSelectedLibraryArtifacts)
    {
        context.deleteSelectedLibraryArtifacts(true, false);
    }
}

void ExecuteDeleteSelectedBinauralArtifactsInteraction(
    ShellLibraryInteractionContext const& context)
{
    if (context.deleteSelectedLibraryArtifacts)
    {
        context.deleteSelectedLibraryArtifacts(false, true);
    }
}

void ExecuteModifyLibraryQueueJobInteraction(
    ShellLibraryInteractionContext const& context,
    int64_t const queueJobId,
    ShellLibraryQueueMutationAction const action)
{
    if (context.modifyLibraryQueueJob)
    {
        context.modifyLibraryQueueJob(queueJobId, action);
    }
}

void ExecuteRemoveHistoryJobInteraction(
    ShellLibraryInteractionContext const& context,
    std::optional<ShellHistoryJobActionTarget> const& target)
{
    if (!target)
    {
        if (context.updateActionSummary)
        {
            context.updateActionSummary(
                L"The selected history item could not be resolved.");
        }
        return;
    }

    if (context.removeHistoryJob)
    {
        context.removeHistoryJob(target->historyJobId, target->title);
    }
}

void ExecuteClearHistoryInteraction(
    ShellLibraryInteractionContext const& context)
{
    if (context.clearHistory)
    {
        context.clearHistory();
    }
}
} // namespace Stereo2Spatial
