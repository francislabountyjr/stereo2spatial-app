#include "pch.h"
#include "Shell/Maintenance/ShellMaintenanceCommands.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Data/GenerationHistoryDatabase.h"
#include "Shell/Library/LibraryMaintenance.h"

#include <filesystem>
#include <string_view>

using namespace winrt;
using namespace Windows::Foundation;

namespace fs = std::filesystem;

namespace
{
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;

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
IAsyncAction ExecuteImportLibraryRootCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess)
{
    apartment_context ui;
    auto const cancellation = co_await winrt::get_cancellation_token();
    auto onUiThread = true;
    auto cancelled = false;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::ImportLibraryRoot))
        {
            co_return;
        }

        auto const sourcePath = std::wstring(co_await context.pickFolderPathAsync(
            ShellFolderPickerPurpose::LibraryImport));
        if (sourcePath.empty())
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::ImportLibraryRoot, true);
        context.raiseLibraryPropertyChanges();
        context.updateActionSummary(L"Scanning the selected music folder...");

        ShellLibraryRootImportExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = ExecuteLibraryRootImport(
            context.stateRootPath,
            fs::path(sourcePath),
            [cancellation]() noexcept
            {
                return cancellation();
            });

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::ImportLibraryRoot, false);
        context.raiseLibraryPropertyChanges();

        if (!result.errorSummary.empty())
        {
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.queueRefresh(hstring{
            BuildLibraryImportSummary(
                result.displayName,
                result.scanFailureCount)});
    }
    catch (winrt::hresult_canceled const&)
    {
        cancelled = true;
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (cancelled)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellMaintenanceBusyState::ImportLibraryRoot, false);
        context.raiseLibraryPropertyChanges();
        context.updateActionSummary(L"Library import cancelled.");
        co_return;
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellMaintenanceBusyState::ImportLibraryRoot, false);
        context.raiseLibraryPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"library.import_async",
            L"Importing a library root failed unexpectedly.",
            L"Couldn't add the selected music folder.");
    }
}

IAsyncAction ExecuteRemoveLibraryRootCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    std::wstring rootPath,
    std::wstring displayName)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (rootPath.empty())
        {
            context.updateActionSummary(L"The selected library folder is invalid.");
            co_return;
        }

        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::RemoveLibraryRoot))
        {
            co_return;
        }

        auto const confirmed = co_await context.confirmActionAsync(
            L"Remove library folder?",
            std::wstring(L"Stereo2Spatial will stop tracking \"") + displayName +
                L"\" and remove its indexed tracks and queued jobs from the app. Activity history and files on disk, including generated outputs, will stay untouched.",
            L"Remove");
        if (!confirmed)
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::RemoveLibraryRoot, true);
        context.raiseLibraryPropertyChanges();
        context.updateActionSummary(L"Removing the library folder from the app...");

        ShellLibraryRootRemovalExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = ExecuteLibraryRootRemoval(
            context.stateRootPath,
            rootPath);

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::RemoveLibraryRoot, false);
        context.raiseLibraryPropertyChanges();

        if (!result.errorSummary.empty())
        {
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.queueRefresh(hstring{
            BuildLibraryRootRemovalSummary(
                result.displayName,
                result.removedTrackCount,
                result.removedQueueJobCount)});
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
        operationAccess.setBusy(ShellMaintenanceBusyState::RemoveLibraryRoot, false);
        context.raiseLibraryPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"library.remove_root_async",
            L"Removing a library root failed unexpectedly.",
            L"Couldn't remove the selected library folder.");
    }
}

IAsyncAction ExecuteRescanLibraryCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess)
{
    apartment_context ui;
    auto const cancellation = co_await winrt::get_cancellation_token();
    auto onUiThread = true;
    auto cancelled = false;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::RescanLibrary))
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::RescanLibrary, true);
        context.raiseLibraryPropertyChanges();
        context.updateActionSummary(L"Refreshing music folders...");

        ShellLibraryRescanExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = ExecuteLibraryRescan(
            context.stateRootPath,
            [cancellation]() noexcept
            {
                return cancellation();
            });

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::RescanLibrary, false);
        context.raiseLibraryPropertyChanges();

        if (!result.errorSummary.empty())
        {
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.queueRefresh(hstring{BuildLibraryRescanSummary(result.scanFailureCount)});
    }
    catch (winrt::hresult_canceled const&)
    {
        cancelled = true;
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (cancelled)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellMaintenanceBusyState::RescanLibrary, false);
        context.raiseLibraryPropertyChanges();
        context.updateActionSummary(L"Library refresh cancelled.");
        co_return;
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellMaintenanceBusyState::RescanLibrary, false);
        context.raiseLibraryPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"library.rescan_async",
            L"Rescanning the library failed unexpectedly.",
            L"Couldn't refresh the tracked music folders.");
    }
}

IAsyncAction ExecuteRemoveHistoryJobCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    int64_t const historyJobId,
    std::wstring title)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (historyJobId == 0)
        {
            context.updateActionSummary(L"The selected history item is invalid.");
            co_return;
        }

        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::HistoryMutation))
        {
            co_return;
        }

        auto const confirmed = co_await context.confirmActionAsync(
            L"Remove history item?",
            std::wstring(L"Stereo2Spatial will remove the activity entry for \"") + title +
                L"\" from the app log only. Generated files on disk will stay untouched.",
            L"Remove");
        if (!confirmed)
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, true);
        context.raiseProjectionPropertyChanges();
        context.updateActionSummary(L"Removing the history item from the app...");

        hstring errorSummary;
        bool removed = false;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            removed = HistoryDb::DeleteHistoryEntry(context.stateRootPath, historyJobId);
        }
        catch (std::exception const& error)
        {
            errorSummary = hstring{L"Failed to remove the history item: "} + ToMessageHString(error);
        }
        catch (...)
        {
            errorSummary = L"Failed to remove the history item.";
        }

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, false);
        context.raiseProjectionPropertyChanges();

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        if (!removed)
        {
            context.updateActionSummary(L"The selected history item is no longer available.");
            context.queueRefresh(L"");
            co_return;
        }

        context.queueRefresh(L"Removed the selected history item from the app log.");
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
        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, false);
        context.raiseProjectionPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"history.remove_async",
            L"Removing a history item failed unexpectedly.",
            L"Couldn't remove the selected history item.");
    }
}

IAsyncAction ExecuteClearHistoryCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    size_t const historyJobTotalCount)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (historyJobTotalCount == 0)
        {
            context.updateActionSummary(L"No activity history exists yet.");
            co_return;
        }

        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::HistoryMutation))
        {
            co_return;
        }

        auto const confirmed = co_await context.confirmActionAsync(
            L"Clear generation history?",
            L"Stereo2Spatial will remove all activity history from the app log. Generated files on disk will stay untouched.",
            L"Clear history");
        if (!confirmed)
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, true);
        context.raiseProjectionPropertyChanges();
        context.updateActionSummary(L"Clearing the activity history from the app...");

        hstring errorSummary;
        size_t removedCount = 0;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            removedCount = HistoryDb::ClearHistory(context.stateRootPath);
        }
        catch (std::exception const& error)
        {
            errorSummary = hstring{L"Failed to clear history: "} + ToMessageHString(error);
        }
        catch (...)
        {
            errorSummary = L"Failed to clear history.";
        }

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, false);
        context.raiseProjectionPropertyChanges();

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        context.queueRefresh(hstring{
            std::wstring(L"Cleared ") + std::to_wstring(removedCount) + L" history item(s) from the app log."});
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
        operationAccess.setBusy(ShellMaintenanceBusyState::HistoryMutation, false);
        context.raiseProjectionPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"history.clear_async",
            L"Clearing generation history failed unexpectedly.",
            L"Couldn't clear generation history.");
    }
}

IAsyncAction ExecuteOpenDiagnosticsStateFolderCommandAsync(
    ShellMaintenanceCommandContext context,
    std::wstring stateRootPath)
{
    try
    {
        co_await context.openShellFolderAsync(
            std::move(stateRootPath),
            ShellDiagnosticsFolderTarget::StateRoot);
    }
    catch (...)
    {
        context.reportUnexpectedAsyncFailure(
            std::current_exception(),
            L"diagnostics.open_state_async",
            L"Opening the app state folder failed unexpectedly.",
            L"Couldn't open the app state folder.");
    }
}

IAsyncAction ExecuteOpenDiagnosticsLogsFolderCommandAsync(
    ShellMaintenanceCommandContext context,
    std::wstring logsPath)
{
    try
    {
        co_await context.openShellFolderAsync(
            std::move(logsPath),
            ShellDiagnosticsFolderTarget::LogsRoot);
    }
    catch (...)
    {
        context.reportUnexpectedAsyncFailure(
            std::current_exception(),
            L"diagnostics.open_logs_async",
            L"Opening the logs folder failed unexpectedly.",
            L"Couldn't open the logs folder.");
    }
}

IAsyncAction ExecuteExportDiagnosticsPackageCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellMaintenanceBusyState::ExportDiagnostics))
        {
            co_return;
        }

        auto const exportRoot = std::wstring(co_await context.pickFolderPathAsync(
            ShellFolderPickerPurpose::DiagnosticsExport));
        if (exportRoot.empty())
        {
            co_return;
        }

        operationAccess.setBusy(ShellMaintenanceBusyState::ExportDiagnostics, true);
        context.updateActionSummary(L"Exporting diagnostics package...");

        hstring errorSummary;
        ShellDiagnosticsExportWorkflowResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            result = ExecuteDiagnosticsExport(exportRoot);
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"diagnostics.export",
                L"Diagnostics package export failed.",
                error);
            errorSummary = hstring{L"Couldn't export diagnostics package: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"diagnostics.export",
                L"Diagnostics package export failed.");
            errorSummary = L"Couldn't export diagnostics package.";
        }

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellMaintenanceBusyState::ExportDiagnostics, false);

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        context.updateActionSummary(hstring{
            BuildDiagnosticsExportSuccessSummary(
                result.exportedLogCount,
                result.exportedDumpCount)});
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
        operationAccess.setBusy(ShellMaintenanceBusyState::ExportDiagnostics, false);
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"diagnostics.export_async",
            L"Diagnostics export failed unexpectedly.",
            L"Couldn't export diagnostics package.");
    }
}
} // namespace Stereo2Spatial
