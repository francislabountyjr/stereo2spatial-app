#pragma once

#include "Shell/Maintenance/ShellMaintenanceOperationState.h"
#include "Shell/Settings/DiagnosticsWorkflow.h"
#include "Shell/Infrastructure/ShellFolderPickerWorkflow.h"

#include <exception>
#include <functional>
#include <string>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellMaintenanceCommandContext
{
    std::wstring stateRootPath;
    std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
        ShellFolderPickerPurpose purpose)>
        pickFolderPathAsync;
    std::function<winrt::Windows::Foundation::IAsyncOperation<bool>(
        std::wstring title,
        std::wstring content,
        std::wstring primaryButtonText)>
        confirmActionAsync;
    std::function<winrt::Windows::Foundation::IAsyncAction(
        std::wstring folderPath,
        ShellDiagnosticsFolderTarget target)>
        openShellFolderAsync;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raiseProjectionPropertyChanges;
    std::function<void(winrt::hstring const& summary)> queueRefresh;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

enum class ShellMaintenanceBusyState : uint8_t
{
    ImportLibraryRoot,
    RemoveLibraryRoot,
    RescanLibrary,
    HistoryMutation,
    ExportDiagnostics,
};

struct ShellMaintenanceOperationAccess
{
    std::function<bool(ShellMaintenanceBusyState busyState)> isBusy;
    std::function<void(ShellMaintenanceBusyState busyState, bool value)> setBusy;
};

inline ShellMaintenanceOperationAccess BindShellMaintenanceOperationState(
    ShellMaintenanceOperationState& state)
{
    return ShellMaintenanceOperationAccess{
        .isBusy =
            [&state](ShellMaintenanceBusyState const busyState)
        {
            switch (busyState)
            {
            case ShellMaintenanceBusyState::ImportLibraryRoot:
                return state.importLibraryRootInFlight;
            case ShellMaintenanceBusyState::RemoveLibraryRoot:
                return state.removeLibraryRootInFlight;
            case ShellMaintenanceBusyState::RescanLibrary:
                return state.rescanLibraryInFlight;
            case ShellMaintenanceBusyState::HistoryMutation:
                return state.historyMutationInFlight;
            case ShellMaintenanceBusyState::ExportDiagnostics:
                return state.exportDiagnosticsInFlight;
            }

            return false;
        },
        .setBusy =
            [&state](ShellMaintenanceBusyState const busyState, bool const value)
        {
            switch (busyState)
            {
            case ShellMaintenanceBusyState::ImportLibraryRoot:
                state.importLibraryRootInFlight = value;
                break;
            case ShellMaintenanceBusyState::RemoveLibraryRoot:
                state.removeLibraryRootInFlight = value;
                break;
            case ShellMaintenanceBusyState::RescanLibrary:
                state.rescanLibraryInFlight = value;
                break;
            case ShellMaintenanceBusyState::HistoryMutation:
                state.historyMutationInFlight = value;
                break;
            case ShellMaintenanceBusyState::ExportDiagnostics:
                state.exportDiagnosticsInFlight = value;
                break;
            }
        },
    };
}

winrt::Windows::Foundation::IAsyncAction ExecuteImportLibraryRootCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess);
winrt::Windows::Foundation::IAsyncAction ExecuteRemoveLibraryRootCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    std::wstring rootPath,
    std::wstring displayName);
winrt::Windows::Foundation::IAsyncAction ExecuteRescanLibraryCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess);
winrt::Windows::Foundation::IAsyncAction ExecuteRemoveHistoryJobCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    int64_t historyJobId,
    std::wstring title);
winrt::Windows::Foundation::IAsyncAction ExecuteClearHistoryCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess,
    size_t historyJobTotalCount);
winrt::Windows::Foundation::IAsyncAction ExecuteOpenDiagnosticsStateFolderCommandAsync(
    ShellMaintenanceCommandContext context,
    std::wstring stateRootPath);
winrt::Windows::Foundation::IAsyncAction ExecuteOpenDiagnosticsLogsFolderCommandAsync(
    ShellMaintenanceCommandContext context,
    std::wstring logsPath);
winrt::Windows::Foundation::IAsyncAction ExecuteExportDiagnosticsPackageCommandAsync(
    ShellMaintenanceCommandContext context,
    ShellMaintenanceOperationAccess operationAccess);
} // namespace Stereo2Spatial
