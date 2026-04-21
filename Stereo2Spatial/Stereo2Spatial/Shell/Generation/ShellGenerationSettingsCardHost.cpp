#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"
#include "ShellGenerationSettingsCardHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellGenerationSettingsCardHost::~ShellGenerationSettingsCardHost()
{
    DetachPropertyChangeNotifier();
}

void ShellGenerationSettingsCardHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellGenerationSettingsCardHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentSectionReadAccess = m_sectionReadAccess.lock();
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentGenerationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const currentMaintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentSectionReadAccess == sectionReadAccess &&
        currentConfigurationReadAccess == configurationReadAccess &&
        currentCatalogReadAccess == catalogReadAccess &&
        currentGenerationAssetsReadAccess == generationAssetsReadAccess &&
        currentMaintenanceReadAccess == maintenanceReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_sectionReadAccess = sectionReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_catalogReadAccess = catalogReadAccess;
    m_generationAssetsReadAccess = generationAssetsReadAccess;
    m_maintenanceReadAccess = maintenanceReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kGenerationPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kGenerationPropertyNames);
}

::Stereo2Spatial::ShellViewSection const* ShellGenerationSettingsCardHost::CurrentSection() const noexcept
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock())
    {
        return sectionReadAccess->CurrentSection();
    }

    return nullptr;
}

::Stereo2Spatial::ShellConfigurationDomainState const* ShellGenerationSettingsCardHost::ConfigurationDomainState() const noexcept
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        return configurationReadAccess->ConfigurationDomainState();
    }

    return nullptr;
}

::Stereo2Spatial::ShellCatalogDomainState const* ShellGenerationSettingsCardHost::CatalogDomainState() const noexcept
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        return catalogReadAccess->CatalogDomainState();
    }

    return nullptr;
}

::Stereo2Spatial::ShellGenerationAssetsDomainState const* ShellGenerationSettingsCardHost::GenerationAssetsDomainState() const noexcept
{
    if (auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock())
    {
        return generationAssetsReadAccess->GenerationAssetsDomainState();
    }

    return nullptr;
}

::Stereo2Spatial::ShellMaintenanceOperationState const* ShellGenerationSettingsCardHost::MaintenanceOperationState() const noexcept
{
    if (auto const maintenanceReadAccess = m_maintenanceReadAccess.lock())
    {
        return maintenanceReadAccess->MaintenanceOperationState();
    }

    return nullptr;
}

event_token ShellGenerationSettingsCardHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellGenerationSettingsCardHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellGenerationSettingsCardHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
