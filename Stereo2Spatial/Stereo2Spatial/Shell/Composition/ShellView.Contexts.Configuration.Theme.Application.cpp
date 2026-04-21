#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellThemeResourceApplicationContext ShellView::BuildThemeResourceApplicationContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellThemeResourceApplicationContext({
        .applyThemeResources =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->ApplyResolvedThemeResources();
            }
        },
        .logHresultError =
            [](
                std::wstring_view const eventName,
                std::wstring_view const message,
                winrt::hresult_error const& error)
        {
            ::Stereo2Spatial::LogDiagnosticsException(
                eventName,
                message,
                error);
        },
        .logStdException =
            [](
                std::wstring_view const eventName,
                std::wstring_view const message,
                std::exception const& error)
        {
            ::Stereo2Spatial::LogDiagnosticsException(
                eventName,
                message,
                error);
        },
        .logUnknownException =
            [](
                std::wstring_view const eventName,
                std::wstring_view const message)
        {
            ::Stereo2Spatial::LogDiagnosticsUnknownException(
                eventName,
                message);
        },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
