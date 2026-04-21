#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "ShellBehaviorSettingsCardHost.g.h"

namespace Stereo2Spatial
{
class ShellBehaviorSettingsCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellBehaviorSettingsCardHost : ShellBehaviorSettingsCardHostT<ShellBehaviorSettingsCardHost>
{
    ShellBehaviorSettingsCardHost() = default;
    ~ShellBehaviorSettingsCardHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    bool RestoreLastSessionEnabled() const;
    void RestoreLastSessionEnabled(bool value);
    bool AutoDeleteSpatialArtifactEnabled() const;
    void AutoDeleteSpatialArtifactEnabled(bool value);
    bool AutoSkipBinauralArtifactEnabled() const;
    void AutoSkipBinauralArtifactEnabled(bool value);
    bool QueueCompletionNotificationsEnabled() const;
    void QueueCompletionNotificationsEnabled(bool value);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 4> kBehaviorPropertyNames{
        L"RestoreLastSessionEnabled",
        L"AutoDeleteSpatialArtifactEnabled",
        L"AutoSkipBinauralArtifactEnabled",
        L"QueueCompletionNotificationsEnabled",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellBehaviorSettingsCardHost : ShellBehaviorSettingsCardHostT<ShellBehaviorSettingsCardHost, implementation::ShellBehaviorSettingsCardHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
