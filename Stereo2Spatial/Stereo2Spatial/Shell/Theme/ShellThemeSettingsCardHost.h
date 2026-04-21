#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.h>

#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "ShellThemeSettingsCardHost.g.h"

namespace Stereo2Spatial
{
class ShellThemeCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellThemeSettingsCardHost : ShellThemeSettingsCardHostT<ShellThemeSettingsCardHost>
{
    ShellThemeSettingsCardHost() = default;
    ~ShellThemeSettingsCardHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellThemeCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    bool CanResetCustomTheme() const;
    int32_t ThemePresetSelectionIndex() const;
    winrt::Windows::UI::Color ThemeInkColor() const;
    winrt::Windows::UI::Color ThemeSurfaceColor() const;
    winrt::Windows::UI::Color ThemeSurfaceRaisedColor() const;
    winrt::Windows::UI::Color ThemeSurfaceQuietColor() const;
    winrt::Windows::UI::Color ThemeAccentColor() const;
    winrt::Windows::UI::Color ThemeAccentSoftColor() const;
    winrt::Windows::UI::Color ThemeTextStrongColor() const;
    winrt::Windows::UI::Color ThemeTextMutedColor() const;
    winrt::Windows::UI::Color ThemeBorderToneColor() const;
    winrt::hstring ThemeInkHex() const;
    winrt::hstring ThemeSurfaceHex() const;
    winrt::hstring ThemeSurfaceRaisedHex() const;
    winrt::hstring ThemeSurfaceQuietHex() const;
    winrt::hstring ThemeAccentHex() const;
    winrt::hstring ThemeAccentSoftHex() const;
    winrt::hstring ThemeTextStrongHex() const;
    winrt::hstring ThemeTextMutedHex() const;
    winrt::hstring ThemeBorderToneHex() const;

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

  private:
    static constexpr std::array<std::wstring_view, 20> kThemePropertyNames{
        L"CanResetCustomTheme",
        L"ThemePresetSelectionIndex",
        L"ThemeInkColor",
        L"ThemeSurfaceColor",
        L"ThemeSurfaceRaisedColor",
        L"ThemeSurfaceQuietColor",
        L"ThemeAccentColor",
        L"ThemeAccentSoftColor",
        L"ThemeTextStrongColor",
        L"ThemeTextMutedColor",
        L"ThemeBorderToneColor",
        L"ThemeInkHex",
        L"ThemeSurfaceHex",
        L"ThemeSurfaceRaisedHex",
        L"ThemeSurfaceQuietHex",
        L"ThemeAccentHex",
        L"ThemeAccentSoftHex",
        L"ThemeTextStrongHex",
        L"ThemeTextMutedHex",
        L"ThemeBorderToneHex",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellThemeCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellThemeSettingsCardHost : ShellThemeSettingsCardHostT<ShellThemeSettingsCardHost, implementation::ShellThemeSettingsCardHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
