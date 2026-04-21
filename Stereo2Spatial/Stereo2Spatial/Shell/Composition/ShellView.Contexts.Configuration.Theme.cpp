#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellThemeInteractionContext ShellView::BuildThemeInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellThemeInteractionContext({
        .themeCoordinator = &m_configurationDomainState.themeCoordinator,
        .settingsStore = &m_configurationDomainState.settingsStore,
        .loadThemeSettings = {},
        .persistTheme = {},
        .tryApplyThemeResources =
            [weak](std::wstring_view const operation)
        {
            if (auto self = weak.get())
            {
                return self->TryApplyResolvedThemeResources(operation);
            }

            return false;
        },
        .raisePropertyChanged =
            [weak](std::wstring_view const propertyName)
        {
            if (auto self = weak.get())
            {
                self->RaisePropertyChanged(propertyName);
            }
        },
        .queueThemeVisualProbe =
            [weak](std::wstring_view const operation)
        {
            if (auto self = weak.get())
            {
                self->QueueThemeVisualProbe(operation);
            }
        },
        .updateActionSummary =
            [weak](std::wstring_view const summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(hstring{summary});
            }
        },
        .logDiagnosticsWarning =
            [](
                std::wstring_view const eventName,
                std::wstring_view const message,
                std::wstring_view const details)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                eventName,
                message,
                details);
        },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
