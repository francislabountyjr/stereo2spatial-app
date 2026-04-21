#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::AttachThemeCommandHandlers()
{
    auto const weak = get_weak();

    m_shellThemeCommands->AttachConfigurationReadAccess(m_shellConfigurationReadAccess);
    m_shellThemeCommands->AttachQueueThemePresetSelectionStateHandler(
        [weak](std::wstring presetId, bool isDropDownOpen) -> std::optional<std::wstring>
        {
            if (auto self = weak.get())
            {
                return ::Stereo2Spatial::HandleThemePresetSelectionChanged(
                    self->m_configurationDomainState.themeInteractionState,
                    presetId,
                    isDropDownOpen);
            }

            return std::nullopt;
        });
    m_shellThemeCommands->AttachTakePendingThemePresetSelectionStateHandler(
        [weak]() -> std::optional<std::wstring>
        {
            if (auto self = weak.get())
            {
                return ::Stereo2Spatial::TakePendingThemePresetSelection(
                    self->m_configurationDomainState.themeInteractionState);
            }

            return std::nullopt;
        });
    m_shellThemeCommands->AttachThemeInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildThemeInteractionContext();
            }

            return ::Stereo2Spatial::ShellThemeInteractionContext{};
        });
    m_shellThemeCommands->AttachApplyPendingThemePresetSelectionHandler(
        [weak](std::wstring presetId)
        {
            if (auto self = weak.get())
            {
                self->DispatcherQueue().TryEnqueue(
                    [weak, presetId = std::move(presetId)]() mutable
                    {
                        if (auto inner = weak.get())
                        {
                            ::Stereo2Spatial::ExecuteThemePresetSelectionInteraction(
                                inner->BuildThemeInteractionContext(),
                                presetId,
                                true);
                        }
                    });
            }
        });
    m_shellThemeCommands->AttachSetThemeColorHandler(
        [weak](std::wstring roleId, winrt::Windows::UI::Color color)
        {
            if (auto self = weak.get())
            {
                self->DispatcherQueue().TryEnqueue(
                    [weak, roleId = std::move(roleId), color]() mutable
                    {
                        if (auto inner = weak.get())
                        {
                            ::Stereo2Spatial::ExecuteThemeColorInteraction(
                                inner->BuildThemeInteractionContext(),
                                roleId,
                                color);
                        }
                    });
            }
        });
}
} // namespace winrt::Stereo2Spatial::implementation
