#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "ShellDiagnosticsSettingsCardHost.g.h"

namespace Stereo2Spatial
{
class ShellDiagnosticsCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellDiagnosticsSettingsCardHost : ShellDiagnosticsSettingsCardHostT<ShellDiagnosticsSettingsCardHost>
{
    ShellDiagnosticsSettingsCardHost() = default;
    ~ShellDiagnosticsSettingsCardHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring LogsPath() const;
    bool CollectStartupTracesEnabled() const;
    void CollectStartupTracesEnabled(bool value);
    bool CollectCrashDumpsEnabled() const;
    void CollectCrashDumpsEnabled(bool value);
    void OnOpenStateFolderClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnOpenLogsFolderClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnExportDiagnosticsPackageClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 3> kDiagnosticsPropertyNames{
        L"LogsPath",
        L"CollectStartupTracesEnabled",
        L"CollectCrashDumpsEnabled",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellDiagnosticsSettingsCardHost : ShellDiagnosticsSettingsCardHostT<ShellDiagnosticsSettingsCardHost, implementation::ShellDiagnosticsSettingsCardHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
