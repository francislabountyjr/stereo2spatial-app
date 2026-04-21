#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "ShellSettingsSurfaceHost.g.h"

namespace Stereo2Spatial
{
class ShellBehaviorSettingsCommands;
class ShellDiagnosticsCommands;
class ShellGenerationSettingsCommands;
class ShellPropertyChangeNotifier;
class ShellThemeCommands;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellBehaviorSettingsCardHost;
struct ShellDiagnosticsSettingsCardHost;
struct ShellGenerationSettingsCardHost;
struct ShellThemeSettingsCardHost;

struct ShellSettingsSurfaceHost : ShellSettingsSurfaceHostT<ShellSettingsSurfaceHost>
{
    ShellSettingsSurfaceHost() = default;
    ~ShellSettingsSurfaceHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> const& behaviorCommands,
        std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> const& diagnosticsCommands,
        std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> const& generationCommands,
        std::shared_ptr<::Stereo2Spatial::ShellThemeCommands> const& themeCommands,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost BehaviorSettingsCardHost();
    winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost DiagnosticsSettingsCardHost();
    winrt::Stereo2Spatial::ShellGenerationSettingsCardHost GenerationSettingsCardHost();
    winrt::Stereo2Spatial::ShellThemeSettingsCardHost ThemeSettingsCardHost();

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 4> kSettingsSurfacePropertyNames{
        L"BehaviorSettingsCardHost",
        L"DiagnosticsSettingsCardHost",
        L"GenerationSettingsCardHost",
        L"ThemeSettingsCardHost",
    };

    void RaiseSettingsSurfacePropertyChanges();
    void RaisePropertyChanged(std::wstring_view propertyName);

    std::weak_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_generationAssetsReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_maintenanceReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> m_behaviorCommands;
    std::weak_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> m_diagnosticsCommands;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> m_generationCommands;
    std::weak_ptr<::Stereo2Spatial::ShellThemeCommands> m_themeCommands;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost m_behaviorSettingsCardHost{nullptr};
    winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost m_diagnosticsSettingsCardHost{nullptr};
    winrt::Stereo2Spatial::ShellGenerationSettingsCardHost m_generationSettingsCardHost{nullptr};
    winrt::Stereo2Spatial::ShellThemeSettingsCardHost m_themeSettingsCardHost{nullptr};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellSettingsSurfaceHost : ShellSettingsSurfaceHostT<ShellSettingsSurfaceHost, implementation::ShellSettingsSurfaceHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
