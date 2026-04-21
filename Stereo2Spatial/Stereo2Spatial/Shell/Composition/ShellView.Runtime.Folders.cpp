#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Settings/DiagnosticsWorkflow.h"
#include "Shell/Infrastructure/ShellFolderPickerWorkflow.h"

#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.System.h>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Storage;
using namespace Windows::Storage::Pickers;
using namespace Windows::System;

namespace winrt::Stereo2Spatial::implementation
{
IAsyncOperation<hstring> ShellView::PickFolderPathAsync(
    ::Stereo2Spatial::ShellFolderPickerPurpose const purpose)
{
    auto const contract = ::Stereo2Spatial::BuildShellFolderPickerContract(purpose);
    if (m_lifecycleState.windowHandle == nullptr)
    {
        UpdateActionSummary(hstring{contract.unavailableSummary});
        co_return hstring{};
    }

    try
    {
        FolderPicker picker;
        ::Stereo2Spatial::InitializeShellFolderPicker(
            picker,
            contract,
            reinterpret_cast<HWND>(m_lifecycleState.windowHandle));
        auto const pickedStorageFolder = co_await picker.PickSingleFolderAsync();
        auto const pickedFolder = ::Stereo2Spatial::ResolveShellFolderPickerResult(
            contract,
            pickedStorageFolder ? std::wstring(pickedStorageFolder.Path()) : std::wstring{},
            !pickedStorageFolder);
        if (!pickedFolder.immediateSummary.empty())
        {
            UpdateActionSummary(hstring{pickedFolder.immediateSummary});
            co_return hstring{};
        }

        co_return hstring{pickedFolder.pickedPath};
    }
    catch (std::exception const& error)
    {
        ::Stereo2Spatial::LogShellFolderPickerFailure(purpose, error);
    }
    catch (...)
    {
        ::Stereo2Spatial::LogShellFolderPickerFailure(purpose);
    }

    UpdateActionSummary(hstring{contract.pickerFailureSummary});
    co_return hstring{};
}

IAsyncAction ShellView::OpenShellFolderAsync(
    std::wstring_view const folderPath,
    ::Stereo2Spatial::ShellDiagnosticsFolderTarget const target)
{
    auto lifetime = get_strong();
    try
    {
        auto const folder = co_await StorageFolder::GetFolderFromPathAsync(folderPath);
        bool const launched = co_await Launcher::LaunchFolderAsync(folder);
        UpdateActionSummary(hstring{
            ::Stereo2Spatial::BuildOpenDiagnosticsFolderSummary(
                target,
                launched)});
    }
    catch (...)
    {
        UpdateActionSummary(hstring{
            ::Stereo2Spatial::BuildOpenDiagnosticsFolderFailureSummary(target)});
    }
}
} // namespace winrt::Stereo2Spatial::implementation
