#include "pch.h"
#include "Shell/Catalog/CatalogProjectionCommands.h"

#include "Shell/Catalog/CatalogCollectionPresenter.h"
#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Catalog/CatalogViewport.h"
#include "Shell/Catalog/ShellViewProjection.h"

#include <algorithm>
#include <stdexcept>
#include <string_view>

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
winrt::hstring ToMessageHString(std::exception const& error)
{
    auto const* message = error.what();
    if (message == nullptr)
    {
        return {};
    }

    return winrt::to_hstring(std::string_view(message));
}

::Stereo2Spatial::ShellViewProjectionOptions RequireProjectionOptions(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context)
{
    if (!context.currentProjectionOptions)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.currentProjectionOptions is required.");
    }

    return context.currentProjectionOptions();
}

void RequireApplyPublicationPlan(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context,
    ::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
{
    if (!context.applyPublicationPlan)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.applyPublicationPlan is required.");
    }

    context.applyPublicationPlan(plan);
}

void RefreshProjectedLibraryTracksViewCore(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context)
{
    if (!context.reconcileLibraryTracksView)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.reconcileLibraryTracksView is required.");
    }

    auto const publicationPlan = ::Stereo2Spatial::BuildShellSnapshotPublicationPlan(
        ::Stereo2Spatial::ShellSnapshotPublicationKind::ProjectedLibraryTracks);
    context.snapshotState.ProjectedSnapshot().libraryTracks =
        ::Stereo2Spatial::BuildProjectedLibraryTracks(
            context.snapshotState.LatestSnapshot().libraryTracks,
            RequireProjectionOptions(context));
    context.reconcileLibraryTracksView(
        context.snapshotState.ProjectedSnapshot().libraryTracks);
    RequireApplyPublicationPlan(context, publicationPlan);
}

void RefreshProjectedLibraryQueueViewCore(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context)
{
    if (!context.reconcileLibraryQueueView)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.reconcileLibraryQueueView is required.");
    }

    auto publicationPlan = ::Stereo2Spatial::BuildShellSnapshotPublicationPlan(
        ::Stereo2Spatial::ShellSnapshotPublicationKind::ProjectedLibraryQueue);
    auto const projectionOptions = RequireProjectionOptions(context);
    auto const wasQueueEmpty =
        context.snapshotState.ProjectedSnapshot().libraryQueue.empty();
    context.snapshotState.ProjectedSnapshot().libraryQueue =
        ::Stereo2Spatial::BuildProjectedLibraryQueue(
            context.snapshotState.LatestSnapshot().libraryQueue,
            projectionOptions.searchQuery);
    auto const isQueueEmpty =
        context.snapshotState.ProjectedSnapshot().libraryQueue.empty();
    context.reconcileLibraryQueueView(
        context.snapshotState.ProjectedSnapshot().libraryQueue);
    publicationPlan.raiseLibraryQueueCollectionProperty = false;
    publicationPlan.raiseLibraryQueueStateProperties = wasQueueEmpty != isQueueEmpty;
    RequireApplyPublicationPlan(context, publicationPlan);
}

void RefreshProjectedHistoryJobsViewCore(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context)
{
    if (!context.reconcileHistoryJobsView)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.reconcileHistoryJobsView is required.");
    }

    auto const publicationPlan = ::Stereo2Spatial::BuildShellSnapshotPublicationPlan(
        ::Stereo2Spatial::ShellSnapshotPublicationKind::ProjectedHistoryJobs);
    auto const projectionOptions = RequireProjectionOptions(context);
    context.snapshotState.ProjectedSnapshot().historyJobs =
        ::Stereo2Spatial::BuildProjectedHistoryJobs(
            context.snapshotState.LatestSnapshot().historyJobs,
            projectionOptions.searchQuery);
    context.reconcileHistoryJobsView(
        context.snapshotState.ProjectedSnapshot().historyJobs);
    RequireApplyPublicationPlan(context, publicationPlan);
}

::Stereo2Spatial::ShellLibraryTrackPageResult ExecuteLoadLibraryTrackPage(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context,
    ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
    uint32_t const offset,
    uint32_t const limit)
{
    if (!context.loadLibraryTrackPage)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.loadLibraryTrackPage is required.");
    }

    return context.loadLibraryTrackPage(
        context.stateRootPath,
        projectionOptions,
        offset,
        limit);
}

::Stereo2Spatial::ShellHistoryJobPageResult ExecuteLoadHistoryJobPage(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext const& context,
    std::wstring_view const searchQuery,
    uint32_t const offset,
    uint32_t const limit)
{
    if (!context.loadHistoryJobPage)
    {
        throw std::logic_error("ShellCatalogProjectionCommandContext.loadHistoryJobPage is required.");
    }

    return context.loadHistoryJobPage(
        context.stateRootPath,
        searchQuery,
        offset,
        limit);
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteRefreshProjectedLibraryTracksView(
    ShellCatalogProjectionCommandContext const& context)
{
    RefreshProjectedLibraryTracksViewCore(context);
}

void ExecuteRefreshProjectedLibraryQueueView(
    ShellCatalogProjectionCommandContext const& context)
{
    RefreshProjectedLibraryQueueViewCore(context);
}

void ExecuteRefreshProjectedHistoryJobsView(
    ShellCatalogProjectionCommandContext const& context)
{
    RefreshProjectedHistoryJobsViewCore(context);
}

void ExecuteApplyProjectedLibraryTrackUpdate(
    ShellCatalogProjectionCommandContext const& context,
    LibraryTrackSnapshot const& snapshot)
{
    auto const projectionOptions = RequireProjectionOptions(context);
    auto const updateResult = context.snapshotState.UpdateProjectedLibraryTrack(
        snapshot,
        projectionOptions);
    if (updateResult == ShellSnapshotProjectionUpdateResult::RequiresRefresh)
    {
        RefreshProjectedLibraryTracksViewCore(context);
        return;
    }

    if (updateResult != ShellSnapshotProjectionUpdateResult::UpdatedInPlace)
    {
        return;
    }

    if (!context.tryApplyVisibleLibraryTrackSnapshot)
    {
        RefreshProjectedLibraryTracksViewCore(context);
        return;
    }

    auto const projectedIt = std::find_if(
        context.snapshotState.ProjectedSnapshot().libraryTracks.begin(),
        context.snapshotState.ProjectedSnapshot().libraryTracks.end(),
        [&](LibraryTrackSnapshot const& candidate)
        {
            return candidate.trackId == snapshot.trackId;
        });
    if (projectedIt == context.snapshotState.ProjectedSnapshot().libraryTracks.end())
    {
        RefreshProjectedLibraryTracksViewCore(context);
        return;
    }

    if (context.tryApplyVisibleLibraryTrackSnapshot(
            projectedIt->trackId,
            *projectedIt) == ShellVisibleLibraryTrackUpdateResult::RequiresRefresh)
    {
        RefreshProjectedLibraryTracksViewCore(context);
    }
}

void ExecuteApplyProjectedLibraryTrackUpdates(
    ShellCatalogProjectionCommandContext const& context,
    std::vector<LibraryTrackSnapshot> const& snapshots)
{
    auto const projectionOptions = RequireProjectionOptions(context);
    auto const updateResult = context.snapshotState.UpdateProjectedLibraryTracks(
        snapshots,
        projectionOptions);
    if (updateResult == ShellSnapshotProjectionUpdateResult::RequiresRefresh)
    {
        RefreshProjectedLibraryTracksViewCore(context);
        return;
    }

    if (updateResult != ShellSnapshotProjectionUpdateResult::UpdatedInPlace)
    {
        return;
    }

    if (!context.tryApplyVisibleLibraryTrackSnapshot)
    {
        RefreshProjectedLibraryTracksViewCore(context);
        return;
    }

    for (auto const& snapshot : snapshots)
    {
        auto const projectedIt = std::find_if(
            context.snapshotState.ProjectedSnapshot().libraryTracks.begin(),
            context.snapshotState.ProjectedSnapshot().libraryTracks.end(),
            [&](LibraryTrackSnapshot const& candidate)
            {
                return candidate.trackId == snapshot.trackId;
            });
        if (projectedIt == context.snapshotState.ProjectedSnapshot().libraryTracks.end())
        {
            RefreshProjectedLibraryTracksViewCore(context);
            return;
        }

        if (context.tryApplyVisibleLibraryTrackSnapshot(
                projectedIt->trackId,
                *projectedIt) == ShellVisibleLibraryTrackUpdateResult::RequiresRefresh)
        {
            RefreshProjectedLibraryTracksViewCore(context);
            return;
        }
    }
}

IAsyncAction ExecuteEnsureLibraryTracksLoadedCommandAsync(
    ShellCatalogProjectionCommandContext context,
    ShellCatalogProjectionOperationAccess operationAccess,
    uint32_t const desiredCount,
    uint32_t const pageIncrement)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellCatalogProjectionBusyState::LibraryTrackPageLoad))
        {
            co_return;
        }

        auto const projectionOptions = RequireProjectionOptions(context);
        auto const searchQuery = projectionOptions.searchQuery;
        auto const searchActive = !searchQuery.empty();
        auto const pageLoadPlan = ShellCatalogViewport::BuildPageLoadPlan(
            searchActive,
            context.snapshotState.LatestSnapshot().libraryTrackTotalCount,
            context.snapshotState.LatestSnapshot().libraryTracks.size(),
            desiredCount,
            pageIncrement);
        if (!pageLoadPlan.shouldLoad)
        {
            co_return;
        }

        operationAccess.setBusy(ShellCatalogProjectionBusyState::LibraryTrackPageLoad, true);
        auto const snapshotVersion = context.snapshotState.Version();
        auto const loadedCount = static_cast<uint32_t>(
            context.snapshotState.LatestSnapshot().libraryTracks.size());
        std::vector<LibraryTrackSnapshot> loadedTracks;
        size_t totalCount = context.snapshotState.LatestSnapshot().libraryTrackTotalCount;
        hstring errorSummary;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            auto pageResult = ExecuteLoadLibraryTrackPage(
                context,
                projectionOptions,
                loadedCount,
                pageLoadPlan.targetCount - loadedCount);
            totalCount = pageResult.totalCount;
            loadedTracks = std::move(pageResult.tracks);
        }
        catch (winrt::hresult_error const& error)
        {
            LogDiagnosticsException(
                L"shell.load_more_library_tracks",
                L"Loading more library tracks failed.",
                error);
            errorSummary = hstring{L"Couldn't load more library tracks: "} + error.message();
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"shell.load_more_library_tracks",
                L"Loading more library tracks failed.",
                error);
            errorSummary = hstring{L"Couldn't load more library tracks: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"shell.load_more_library_tracks",
                L"Loading more library tracks failed.");
            errorSummary = L"Couldn't load more library tracks.";
        }

        co_await ui;
        onUiThread = true;
        operationAccess.setBusy(ShellCatalogProjectionBusyState::LibraryTrackPageLoad, false);

        if (!errorSummary.empty())
        {
            if (context.updateActionSummary)
            {
                context.updateActionSummary(errorSummary);
            }
            co_return;
        }

        if (snapshotVersion != context.snapshotState.Version() ||
            RequireProjectionOptions(context).searchQuery != searchQuery)
        {
            co_return;
        }

        context.snapshotState.AppendLibraryTrackPage(
            std::move(loadedTracks),
            totalCount);
        if (context.snapshotState.LatestSnapshot().libraryTracks.size() > loadedCount)
        {
            RefreshProjectedLibraryTracksViewCore(context);
        }

        auto const needsMoreProjectedTracks = ShellCatalogViewport::NeedsProjectedContinuation(
            searchActive,
            desiredCount,
            context.snapshotState.ProjectedSnapshot().libraryTracks.size(),
            context.snapshotState.LatestSnapshot().libraryTracks.size());
        if (!context.snapshotState.LatestSnapshot().libraryTracksFullyLoaded &&
            needsMoreProjectedTracks)
        {
            co_await ExecuteEnsureLibraryTracksLoadedCommandAsync(
                context,
                operationAccess,
                desiredCount,
                pageIncrement);
        }
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellCatalogProjectionBusyState::LibraryTrackPageLoad, false);
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"shell.load_more_library_tracks_async",
                L"Loading more library tracks failed unexpectedly.",
                L"Couldn't load more library tracks.");
        }
    }
}

IAsyncAction ExecuteEnsureHistoryJobsLoadedCommandAsync(
    ShellCatalogProjectionCommandContext context,
    ShellCatalogProjectionOperationAccess operationAccess,
    uint32_t const desiredCount,
    uint32_t const pageIncrement)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellCatalogProjectionBusyState::HistoryJobPageLoad))
        {
            co_return;
        }

        auto const projectionOptions = RequireProjectionOptions(context);
        auto const searchQuery = projectionOptions.searchQuery;
        auto const searchActive = !searchQuery.empty();
        auto const pageLoadPlan = ShellCatalogViewport::BuildPageLoadPlan(
            searchActive,
            context.snapshotState.LatestSnapshot().historyJobTotalCount,
            context.snapshotState.LatestSnapshot().historyJobs.size(),
            desiredCount,
            pageIncrement);
        if (!pageLoadPlan.shouldLoad)
        {
            co_return;
        }

        operationAccess.setBusy(ShellCatalogProjectionBusyState::HistoryJobPageLoad, true);
        auto const snapshotVersion = context.snapshotState.Version();
        auto const loadedCount = static_cast<uint32_t>(
            context.snapshotState.LatestSnapshot().historyJobs.size());
        std::vector<HistoryJobSnapshot> loadedSnapshots;
        size_t totalCount = context.snapshotState.LatestSnapshot().historyJobTotalCount;
        hstring errorSummary;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            auto pageResult = ExecuteLoadHistoryJobPage(
                context,
                searchQuery,
                loadedCount,
                pageLoadPlan.targetCount - loadedCount);
            totalCount = pageResult.totalCount;
            loadedSnapshots = std::move(pageResult.historyJobs);
        }
        catch (winrt::hresult_error const& error)
        {
            LogDiagnosticsException(
                L"shell.load_more_history",
                L"Loading more history jobs failed.",
                error);
            errorSummary = hstring{L"Couldn't load more activity items: "} + error.message();
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"shell.load_more_history",
                L"Loading more history jobs failed.",
                error);
            errorSummary = hstring{L"Couldn't load more activity items: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"shell.load_more_history",
                L"Loading more history jobs failed.");
            errorSummary = L"Couldn't load more activity items.";
        }

        co_await ui;
        onUiThread = true;
        operationAccess.setBusy(ShellCatalogProjectionBusyState::HistoryJobPageLoad, false);

        if (!errorSummary.empty())
        {
            if (context.updateActionSummary)
            {
                context.updateActionSummary(errorSummary);
            }
            co_return;
        }

        if (snapshotVersion != context.snapshotState.Version() ||
            RequireProjectionOptions(context).searchQuery != searchQuery)
        {
            co_return;
        }

        context.snapshotState.AppendHistoryJobPage(
            std::move(loadedSnapshots),
            totalCount);
        if (context.snapshotState.LatestSnapshot().historyJobs.size() > loadedCount)
        {
            RefreshProjectedHistoryJobsViewCore(context);
        }

        auto const needsMoreProjectedHistory = ShellCatalogViewport::NeedsProjectedContinuation(
            searchActive,
            desiredCount,
            context.snapshotState.ProjectedSnapshot().historyJobs.size(),
            context.snapshotState.LatestSnapshot().historyJobs.size());
        if (!context.snapshotState.LatestSnapshot().historyJobsFullyLoaded &&
            needsMoreProjectedHistory)
        {
            co_await ExecuteEnsureHistoryJobsLoadedCommandAsync(
                context,
                operationAccess,
                desiredCount,
                pageIncrement);
        }
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellCatalogProjectionBusyState::HistoryJobPageLoad, false);
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"shell.load_more_history_async",
                L"Loading more history jobs failed unexpectedly.",
                L"Couldn't load more activity items.");
        }
    }
}
} // namespace Stereo2Spatial
