#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellThemeSettingsCardView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellThemeSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellThemeSettingsCardView : ShellThemeSettingsCardViewT<ShellThemeSettingsCardView>
{
    ShellThemeSettingsCardView();

    winrt::Stereo2Spatial::ShellThemeSettingsCardHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellThemeSettingsCardHost const& value);

    void OnThemePresetSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args);
    void OnThemePresetComboBoxDropDownClosed(
        winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Windows::Foundation::IInspectable const& args);
    void OnResetCustomThemeClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnThemeColorPickerColorChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::ColorChangedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

    Microsoft::UI::Xaml::Controls::ComboBox ThemePresetComboBoxElement();
    Microsoft::UI::Xaml::Controls::TextBlock ThemeTextStrongSampleTextBlockElement();
    Microsoft::UI::Xaml::Controls::TextBlock ThemeTextMutedSampleTextBlockElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellThemeSettingsCardHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellThemeSettingsCardView : ShellThemeSettingsCardViewT<ShellThemeSettingsCardView, implementation::ShellThemeSettingsCardView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
