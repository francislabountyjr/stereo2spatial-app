#include "Shell/Infrastructure/ShellFolderPickerWorkflow.h"

#include "Diagnostics/DiagnosticsService.h"

#include <ShObjIdl_core.h>

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/base.h>

namespace
{
using namespace winrt;
using namespace Windows::Storage::Pickers;

void InitializeFolderPickerWindow(FolderPicker const& picker, HWND const windowHandle)
{
    auto initializeWithWindow = picker.as<::IInitializeWithWindow>();
    check_hresult(initializeWithWindow->Initialize(windowHandle));
}

std::wstring PickerPurposeToken(Stereo2Spatial::ShellFolderPickerPurpose const purpose)
{
    switch (purpose)
    {
    case Stereo2Spatial::ShellFolderPickerPurpose::LibraryImport:
        return L"library_import";
    case Stereo2Spatial::ShellFolderPickerPurpose::ModelImport:
        return L"model_import";
    case Stereo2Spatial::ShellFolderPickerPurpose::HrtfImport:
        return L"hrtf_import";
    case Stereo2Spatial::ShellFolderPickerPurpose::DiagnosticsExport:
        return L"diagnostics_export";
    }

    return L"unknown";
}
} // namespace

namespace Stereo2Spatial
{
ShellFolderPickerContract BuildShellFolderPickerContract(
    ShellFolderPickerPurpose const purpose)
{
    switch (purpose)
    {
    case ShellFolderPickerPurpose::LibraryImport:
        return ShellFolderPickerContract{
            .suggestedStartLocation = winrt::Windows::Storage::Pickers::PickerLocationId::MusicLibrary,
            .unavailableSummary = L"Desktop window handle is not ready yet. The library picker cannot open.",
            .cancelledSummary = L"Library import was cancelled.",
            .pathUnavailableSummary = L"The selected library folder did not expose a filesystem path.",
            .pickerFailureSummary = L"Library import failed before the root could be added.",
        };
    case ShellFolderPickerPurpose::ModelImport:
        return ShellFolderPickerContract{
            .suggestedStartLocation = winrt::Windows::Storage::Pickers::PickerLocationId::DocumentsLibrary,
            .unavailableSummary = L"Desktop window handle is not ready yet. The model picker cannot open.",
            .cancelledSummary = L"Model import was cancelled.",
            .pathUnavailableSummary = L"The selected model folder did not expose a filesystem path.",
            .pickerFailureSummary = L"Couldn't add the model.",
        };
    case ShellFolderPickerPurpose::HrtfImport:
        return ShellFolderPickerContract{
            .suggestedStartLocation = winrt::Windows::Storage::Pickers::PickerLocationId::DocumentsLibrary,
            .unavailableSummary = L"Desktop window handle is not ready yet. The HRTF picker cannot open.",
            .cancelledSummary = L"HRTF import was cancelled.",
            .pathUnavailableSummary = L"The selected HRTF folder did not expose a filesystem path.",
            .pickerFailureSummary = L"Couldn't add the HRTF folder.",
        };
    case ShellFolderPickerPurpose::DiagnosticsExport:
    default:
        return ShellFolderPickerContract{
            .suggestedStartLocation = winrt::Windows::Storage::Pickers::PickerLocationId::DocumentsLibrary,
            .unavailableSummary = L"Desktop window handle is not ready yet. The diagnostics export picker cannot open.",
            .cancelledSummary = L"Diagnostics export was cancelled.",
            .pathUnavailableSummary = L"The selected export folder did not expose a filesystem path.",
            .pickerFailureSummary = L"Couldn't open the diagnostics export picker.",
        };
    }
}

ShellFolderPickerResult ResolveShellFolderPickerResult(
    ShellFolderPickerContract const& contract,
    std::wstring_view const pickedPath,
    bool const cancelled)
{
    ShellFolderPickerResult result;
    if (cancelled)
    {
        result.immediateSummary = contract.cancelledSummary;
        return result;
    }

    result.pickedPath = std::wstring(pickedPath);
    if (result.pickedPath.empty())
    {
        result.immediateSummary = contract.pathUnavailableSummary;
    }

    return result;
}

void InitializeShellFolderPicker(
    FolderPicker const& picker,
    ShellFolderPickerContract const& contract,
    HWND const windowHandle)
{
    InitializeFolderPickerWindow(picker, windowHandle);
    picker.SuggestedStartLocation(contract.suggestedStartLocation);
    picker.FileTypeFilter().Append(L"*");
}

void LogShellFolderPickerFailure(
    ShellFolderPickerPurpose const purpose,
    std::exception const& error)
{
    LogDiagnosticsException(
        L"shell.folder_picker",
        std::wstring{L"Opening the "} + PickerPurposeToken(purpose) + L" folder picker failed.",
        error);
}

void LogShellFolderPickerFailure(
    ShellFolderPickerPurpose const purpose)
{
    LogDiagnosticsUnknownException(
        L"shell.folder_picker",
        std::wstring{L"Opening the "} + PickerPurposeToken(purpose) + L" folder picker failed.");
}
} // namespace Stereo2Spatial
