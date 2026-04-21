#include "pch.h"

#include "Shell/Theme/ShellThemeSettingsCardHost.h"

#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"

#include <utility>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::UI;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Stereo2Spatial::implementation
{
void ShellThemeSettingsCardHost::OnThemePresetSelectionChanged(
    IInspectable const& sender,
    SelectionChangedEventArgs const&)
{
    auto const commands = m_commands.lock();
    if (!commands)
    {
        return;
    }

    auto const comboBox = sender.try_as<ComboBox>();
    if (!comboBox)
    {
        return;
    }

    if (comboBox.SelectedIndex() == ThemePresetSelectionIndex())
    {
        return;
    }

    auto const selectedItem = comboBox.SelectedItem().try_as<ComboBoxItem>();
    if (!selectedItem)
    {
        return;
    }

    auto const presetId = unbox_value_or<hstring>(selectedItem.Tag(), hstring{});
    if (presetId.empty())
    {
        return;
    }

    commands->QueueOrApplyThemePresetSelection(
        std::wstring{presetId},
        comboBox.IsDropDownOpen());
}

void ShellThemeSettingsCardHost::OnThemePresetComboBoxDropDownClosed(
    IInspectable const& sender,
    IInspectable const&)
{
    auto const commands = m_commands.lock();
    if (!commands)
    {
        return;
    }

    auto const comboBox = sender.try_as<ComboBox>();
    if (!comboBox)
    {
        return;
    }

    commands->ApplyPendingThemePresetSelection();
}

void ShellThemeSettingsCardHost::OnResetCustomThemeClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ResetCustomTheme();
    }
}

void ShellThemeSettingsCardHost::OnThemeColorPickerColorChanged(
    IInspectable const& sender,
    ColorChangedEventArgs const& args)
{
    auto const commands = m_commands.lock();
    if (!commands)
    {
        return;
    }

    auto const colorPicker = sender.try_as<ColorPicker>();
    if (!colorPicker)
    {
        return;
    }

    auto const roleId = unbox_value_or<hstring>(colorPicker.Tag(), hstring{});
    if (roleId.empty())
    {
        return;
    }

    commands->SetThemeColor(
        std::wstring{roleId},
        args.NewColor());
}
} // namespace winrt::Stereo2Spatial::implementation
