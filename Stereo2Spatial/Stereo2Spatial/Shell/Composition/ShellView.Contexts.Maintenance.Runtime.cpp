#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

#include <exception>
#include <utility>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellMaintenanceCommandContext ShellView::BuildMaintenanceCommandContext()
{
    return ::Stereo2Spatial::BuildShellMaintenanceCommandContext(
        BuildMaintenanceRuntimeServices());
}

::Stereo2Spatial::ShellMaintenanceRuntimeServices ShellView::BuildMaintenanceRuntimeServices()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::ShellMaintenanceRuntimeServices{
        .stateRootPath = m_configurationDomainState.stateRootPath,
        .pickFolderPathAsync =
            [weak](::Stereo2Spatial::ShellFolderPickerPurpose const purpose) -> IAsyncOperation<hstring>
        {
            if (auto self = weak.get())
            {
                co_return co_await self->PickFolderPathAsync(purpose);
            }

            co_return hstring{};
        },
        .confirmActionAsync =
            [weak](
                std::wstring title,
                std::wstring content,
                std::wstring primaryButtonText) -> IAsyncOperation<bool>
        {
            if (auto self = weak.get())
            {
                auto lifetime = self->get_strong();
                ContentDialog dialog;
                dialog.Title(box_value(hstring{title}));
                dialog.Content(box_value(hstring{content}));
                dialog.PrimaryButtonText(hstring{primaryButtonText});
                dialog.CloseButtonText(L"Cancel");
                dialog.DefaultButton(ContentDialogButton::Close);
                dialog.XamlRoot(self->XamlRoot());

                auto const result = co_await dialog.ShowAsync();
                co_return result == ContentDialogResult::Primary;
            }

            co_return false;
        },
        .openShellFolderAsync =
            [weak](
                std::wstring folderPath,
                ::Stereo2Spatial::ShellDiagnosticsFolderTarget const target) -> IAsyncAction
        {
            if (auto self = weak.get())
            {
                co_await self->OpenShellFolderAsync(folderPath, target);
            }
        },
        .updateActionSummary =
            [weak](hstring const& summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(summary);
            }
        },
        .raiseLibraryPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaiseLibraryPropertyChanges();
            }
        },
        .raiseProjectionPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaiseProjectionPropertyChanges();
            }
        },
        .queueRefresh =
            [weak](hstring const& summary)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
                    self->BuildRefreshInteractionContext(),
                    summary);
            }
        },
        .reportUnexpectedAsyncFailure =
            [weak](
                std::exception_ptr const& error,
                std::wstring_view const diagnosticsEventName,
                std::wstring_view const diagnosticsMessage,
                std::wstring_view const userSummary)
        {
            if (auto self = weak.get())
            {
                self->HandleUnexpectedAsyncFailure(
                    error,
                    diagnosticsEventName,
                    diagnosticsMessage,
                    userSummary);
            }
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
