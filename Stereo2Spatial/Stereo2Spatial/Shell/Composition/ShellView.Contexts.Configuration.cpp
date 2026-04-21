#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSectionInteractionContext ShellView::BuildSectionInteractionContext()
{
    auto const dispatcher = DispatcherQueue();
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellSectionInteractionContext({
        .dispatcher = dispatcher,
        .hasSettingsNamespacePrefix = m_configurationDomainState.settingsStore.HasNamespacePrefix(),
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
    });
}

::Stereo2Spatial::ShellSettingsInteractionContext ShellView::BuildSettingsInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellSettingsInteractionContext({
        .settingsCoordinator = &m_configurationDomainState.settingsCoordinator,
        .settingsStore = &m_configurationDomainState.settingsStore,
        .raisePropertyChanged =
            [weak](std::wstring_view const propertyName)
        {
            if (auto self = weak.get())
            {
                self->RaisePropertyChanged(propertyName);
            }
        },
        .queueProjectionRefresh =
            [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteQueueProjectionRefreshInteraction(
                    self->BuildRefreshInteractionContext());
            }
        },
        .applyCrashDumpCollectionSetting =
            [](bool const enabled)
        {
            ::Stereo2Spatial::ApplyCrashDumpCollectionSetting(enabled);
        },
        .logDiagnosticsInfo =
            [](
                std::wstring_view const eventName,
                std::wstring_view const message)
        {
            ::Stereo2Spatial::LogDiagnosticsInfo(
                eventName,
                message);
        },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
