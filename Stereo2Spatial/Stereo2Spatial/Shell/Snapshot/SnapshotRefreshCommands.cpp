#include "pch.h"
#include "Shell/Snapshot/SnapshotRefreshCommands.h"

#include "Diagnostics/DiagnosticsService.h"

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
} // namespace

namespace Stereo2Spatial
{
void QueueShellRefreshWork(
    ShellSnapshotRefreshSchedulerContext const& context,
    bool const requiresReload)
{
    if (requiresReload)
    {
        context.refreshCoordinator.QueueReload();
    }
    else
    {
        context.refreshCoordinator.QueueProjection(
            context.hasLoadedSnapshot && context.hasLoadedSnapshot());
    }

    if (context.refreshCoordinator.IsInFlight())
    {
        return;
    }

    if (context.scheduleQueuedRefresh)
    {
        context.scheduleQueuedRefresh();
    }
}

void StartQueuedShellRefresh(
    ShellSnapshotRefreshSchedulerContext const& context)
{
    auto const operation = context.refreshCoordinator.BeginNext(
        context.hasLoadedSnapshot && context.hasLoadedSnapshot());
    if (!operation.HasWork())
    {
        return;
    }

    if (operation.kind == ShellRefreshOperationKind::Reload)
    {
        if (context.refreshSnapshotAsync)
        {
            context.refreshSnapshotAsync();
        }
        return;
    }

    if (context.reprojectSnapshotAsync)
    {
        context.reprojectSnapshotAsync();
    }
}

IAsyncAction ExecuteRefreshSnapshotCommandAsync(
    ShellSnapshotRefreshCommandContext context)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    auto const loadSnapshot = context.loadSnapshot;
    auto const refreshRequest =
        context.buildRefreshRequest
            ? context.buildRefreshRequest()
            : ShellSnapshotRefreshRequest{};
    ShellSnapshotRefreshResult refreshResult;
    hstring errorSummary;
    try
    {
        if (context.beforeRefreshLoad)
        {
            context.beforeRefreshLoad(refreshRequest);
        }

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            if (!loadSnapshot)
            {
                throw std::logic_error("ShellSnapshotRefreshCommandContext.loadSnapshot is required.");
            }

            refreshResult = loadSnapshot(refreshRequest);
        }
        catch (winrt::hresult_error const& error)
        {
            LogDiagnosticsException(
                L"shell.refresh_snapshot",
                L"Refreshing the shell snapshot failed.",
                error);
            errorSummary = hstring{L"Couldn't refresh the library and app data: "} + error.message();
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"shell.refresh_snapshot",
                L"Refreshing the shell snapshot failed.",
                error);
            errorSummary = hstring{L"Couldn't refresh the library and app data: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"shell.refresh_snapshot",
                L"Refreshing the shell snapshot failed.");
            errorSummary = L"Couldn't refresh the library and app data.";
        }

        co_await ui;
        onUiThread = true;

        if (errorSummary.empty())
        {
            auto const healthWarningSummary =
                refreshResult.snapshot.healthWarningSummary.empty()
                    ? hstring{}
                    : hstring{refreshResult.snapshot.healthWarningSummary};
            if (context.applyLoadedSnapshot)
            {
                context.applyLoadedSnapshot(std::move(refreshResult));
            }
            if (context.publishSnapshot)
            {
                context.publishSnapshot(true);
            }
            if (context.afterSnapshotPublished)
            {
                context.afterSnapshotPublished();
            }
            if (context.ensureStartupQueuePump)
            {
                context.ensureStartupQueuePump();
            }
            if (!healthWarningSummary.empty() && context.updateActionSummary)
            {
                context.updateActionSummary(healthWarningSummary);
            }
        }
        else if (context.updateActionSummary)
        {
            context.updateActionSummary(errorSummary);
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
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"shell.refresh_snapshot_async",
                L"Refreshing the shell snapshot failed after coroutine resumption.",
                L"Couldn't refresh the library and app data.");
        }
    }

    context.refreshCoordinator.CompleteReload();
    if (context.refreshCoordinator.HasPendingWork() &&
        context.scheduleQueuedRefresh)
    {
        context.scheduleQueuedRefresh();
    }
}

IAsyncAction ExecuteReprojectSnapshotCommandAsync(
    ShellSnapshotRefreshCommandContext context)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    auto const snapshot =
        context.latestSnapshot
            ? context.latestSnapshot()
            : ShellDataSnapshot{};
    auto const projectionOptions =
        context.currentProjectionOptions
            ? context.currentProjectionOptions()
            : ShellViewProjectionOptions{};
    auto const snapshotVersion =
        context.snapshotVersion
            ? context.snapshotVersion()
            : 0ULL;
    auto const reprojectSnapshot = context.reprojectSnapshot;
    ShellViewProjectedSnapshot projectedSnapshot;
    hstring errorSummary;
    bool projectionCompleted = false;
    try
    {
        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            if (!reprojectSnapshot)
            {
                throw std::logic_error("ShellSnapshotRefreshCommandContext.reprojectSnapshot is required.");
            }

            projectedSnapshot = reprojectSnapshot(snapshot, projectionOptions);
        }
        catch (winrt::hresult_error const& error)
        {
            LogDiagnosticsException(
                L"shell.reproject_snapshot",
                L"Projecting the shell snapshot failed.",
                error);
            errorSummary = hstring{L"Couldn't update the filtered library view: "} + error.message();
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"shell.reproject_snapshot",
                L"Projecting the shell snapshot failed.",
                error);
            errorSummary = hstring{L"Couldn't update the filtered library view: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"shell.reproject_snapshot",
                L"Projecting the shell snapshot failed.");
            errorSummary = L"Couldn't update the filtered library view.";
        }

        co_await ui;
        onUiThread = true;

        if (!errorSummary.empty())
        {
            if (context.updateActionSummary)
            {
                context.updateActionSummary(errorSummary);
            }
            context.refreshCoordinator.CompleteProjection(false);
            projectionCompleted = true;
        }
        else
        {
            auto const staleProjectionResult =
                context.snapshotVersion &&
                snapshotVersion != context.snapshotVersion();
            if (staleProjectionResult)
            {
                context.refreshCoordinator.CompleteProjection(true);
                projectionCompleted = true;
            }
            else
            {
                if (context.applyProjectedSnapshot)
                {
                    context.applyProjectedSnapshot(std::move(projectedSnapshot));
                }
                if (context.publishSnapshot)
                {
                    context.publishSnapshot(false);
                }
                context.refreshCoordinator.CompleteProjection(false);
                projectionCompleted = true;
            }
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
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"shell.reproject_snapshot_async",
                L"Projecting the shell snapshot failed after coroutine resumption.",
                L"Couldn't update the filtered library view.");
        }
        if (!projectionCompleted)
        {
            context.refreshCoordinator.CompleteProjection(false);
            projectionCompleted = true;
        }
    }

    if (context.refreshCoordinator.HasPendingWork() &&
        context.scheduleQueuedRefresh)
    {
        context.scheduleQueuedRefresh();
    }
}
} // namespace Stereo2Spatial
