#pragma once

#include <Windows.h>

#include <exception>
#include <string>

#include <winrt/Windows.Storage.Pickers.h>

namespace Stereo2Spatial
{
enum class ShellFolderPickerPurpose
{
    LibraryImport,
    ModelImport,
    HrtfImport,
    DiagnosticsExport,
};

struct ShellFolderPickerContract
{
    winrt::Windows::Storage::Pickers::PickerLocationId suggestedStartLocation =
        winrt::Windows::Storage::Pickers::PickerLocationId::DocumentsLibrary;
    std::wstring unavailableSummary;
    std::wstring cancelledSummary;
    std::wstring pathUnavailableSummary;
    std::wstring pickerFailureSummary;
};

struct ShellFolderPickerResult
{
    std::wstring pickedPath;
    std::wstring immediateSummary;
};

[[nodiscard]] ShellFolderPickerContract BuildShellFolderPickerContract(
    ShellFolderPickerPurpose purpose);
void InitializeShellFolderPicker(
    winrt::Windows::Storage::Pickers::FolderPicker const& picker,
    ShellFolderPickerContract const& contract,
    HWND windowHandle);
[[nodiscard]] ShellFolderPickerResult ResolveShellFolderPickerResult(
    ShellFolderPickerContract const& contract,
    std::wstring_view pickedPath,
    bool cancelled);
void LogShellFolderPickerFailure(
    ShellFolderPickerPurpose purpose,
    std::exception const& error);
void LogShellFolderPickerFailure(
    ShellFolderPickerPurpose purpose);
} // namespace Stereo2Spatial
