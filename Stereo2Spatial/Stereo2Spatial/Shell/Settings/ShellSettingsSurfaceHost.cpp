#include "pch.h"

#include "Shell/Settings/ShellSettingsSurfaceHost.h"
#include "ShellSettingsSurfaceHost.g.cpp"

#include "Shell/Infrastructure/ShellOwnedHostUtilities.h"
#include "Shell/Settings/ShellBehaviorSettingsCardHost.h"
#include "Shell/Settings/ShellDiagnosticsSettingsCardHost.h"
#include "Shell/Generation/ShellGenerationSettingsCardHost.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Theme/ShellThemeSettingsCardHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellSettingsSurfaceHost::~ShellSettingsSurfaceHost()
{
}

void ShellSettingsSurfaceHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> const& behaviorCommands,
    std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> const& diagnosticsCommands,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> const& generationCommands,
    std::shared_ptr<::Stereo2Spatial::ShellThemeCommands> const& themeCommands,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentSectionReadAccess = m_sectionReadAccess.lock();
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentGenerationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const currentMaintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const currentBehaviorCommands = m_behaviorCommands.lock();
    auto const currentDiagnosticsCommands = m_diagnosticsCommands.lock();
    auto const currentGenerationCommands = m_generationCommands.lock();
    auto const currentThemeCommands = m_themeCommands.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentSectionReadAccess == sectionReadAccess &&
        currentConfigurationReadAccess == configurationReadAccess &&
        currentCatalogReadAccess == catalogReadAccess &&
        currentGenerationAssetsReadAccess == generationAssetsReadAccess &&
        currentMaintenanceReadAccess == maintenanceReadAccess &&
        currentBehaviorCommands == behaviorCommands &&
        currentDiagnosticsCommands == diagnosticsCommands &&
        currentGenerationCommands == generationCommands &&
        currentThemeCommands == themeCommands &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_sectionReadAccess = sectionReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_catalogReadAccess = catalogReadAccess;
    m_generationAssetsReadAccess = generationAssetsReadAccess;
    m_maintenanceReadAccess = maintenanceReadAccess;
    m_behaviorCommands = behaviorCommands;
    m_diagnosticsCommands = diagnosticsCommands;
    m_generationCommands = generationCommands;
    m_themeCommands = themeCommands;
    m_propertyChangeNotifier = propertyChangeNotifier;
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellBehaviorSettingsCardHost>(
        m_behaviorSettingsCardHost,
        [configurationReadAccess, behaviorCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(behaviorCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellDiagnosticsSettingsCardHost>(
        m_diagnosticsSettingsCardHost,
        [configurationReadAccess, diagnosticsCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(diagnosticsCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellGenerationSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellGenerationSettingsCardHost>(
        m_generationSettingsCardHost,
        [sectionReadAccess, configurationReadAccess, catalogReadAccess, generationAssetsReadAccess, maintenanceReadAccess, generationCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(generationCommands);
            host.AttachPresentationDependencies(
                sectionReadAccess,
                configurationReadAccess,
                catalogReadAccess,
                generationAssetsReadAccess,
                maintenanceReadAccess,
                propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellThemeSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellThemeSettingsCardHost>(
        m_themeSettingsCardHost,
        [configurationReadAccess, themeCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(themeCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
    RaiseSettingsSurfacePropertyChanges();
}

winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost ShellSettingsSurfaceHost::BehaviorSettingsCardHost()
{
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const behaviorCommands = m_behaviorCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellBehaviorSettingsCardHost>(
        m_behaviorSettingsCardHost,
        [configurationReadAccess, behaviorCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(behaviorCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost ShellSettingsSurfaceHost::DiagnosticsSettingsCardHost()
{
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const diagnosticsCommands = m_diagnosticsCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellDiagnosticsSettingsCardHost>(
        m_diagnosticsSettingsCardHost,
        [configurationReadAccess, diagnosticsCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(diagnosticsCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellGenerationSettingsCardHost ShellSettingsSurfaceHost::GenerationSettingsCardHost()
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const maintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const generationCommands = m_generationCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellGenerationSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellGenerationSettingsCardHost>(
        m_generationSettingsCardHost,
        [sectionReadAccess, configurationReadAccess, catalogReadAccess, generationAssetsReadAccess, maintenanceReadAccess, generationCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(generationCommands);
            host.AttachPresentationDependencies(
                sectionReadAccess,
                configurationReadAccess,
                catalogReadAccess,
                generationAssetsReadAccess,
                maintenanceReadAccess,
                propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellThemeSettingsCardHost ShellSettingsSurfaceHost::ThemeSettingsCardHost()
{
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const themeCommands = m_themeCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellThemeSettingsCardHost,
        winrt::Stereo2Spatial::implementation::ShellThemeSettingsCardHost>(
        m_themeSettingsCardHost,
        [configurationReadAccess, themeCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(themeCommands);
            host.AttachPresentationDependencies(configurationReadAccess, propertyChangeNotifier);
        });
}

event_token ShellSettingsSurfaceHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellSettingsSurfaceHost::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellSettingsSurfaceHost::RaiseSettingsSurfacePropertyChanges()
{
    for (auto const propertyName : kSettingsSurfacePropertyNames)
    {
        RaisePropertyChanged(propertyName);
    }
}

void ShellSettingsSurfaceHost::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(
        *this,
        Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
