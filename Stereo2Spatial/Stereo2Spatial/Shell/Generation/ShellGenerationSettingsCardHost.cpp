#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"
#include "ShellGenerationSettingsCardHost.g.cpp"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
winrt::Stereo2Spatial::ModelArchitecture ProjectCatalogArchitecture(
    std::wstring_view const architecture) noexcept
{
    if (architecture == L"waveform")
    {
        return winrt::Stereo2Spatial::ModelArchitecture::Waveform;
    }
    if (architecture == L"legacy_vae")
    {
        return winrt::Stereo2Spatial::ModelArchitecture::LegacyVae;
    }
    return winrt::Stereo2Spatial::ModelArchitecture::Unknown;
}

winrt::Stereo2Spatial::ModelOutputMode ProjectCatalogOutputMode(
    std::wstring_view const outputKind) noexcept
{
    if (outputKind == L"direct_binaural")
    {
        return winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural;
    }
    if (outputKind == L"speaker_layout")
    {
        return winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout;
    }
    return winrt::Stereo2Spatial::ModelOutputMode::Unknown;
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
ShellGenerationSettingsCardHost::ShellGenerationSettingsCardHost()
    : m_downloadModelCatalog(
          winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::ApprovedModelCatalogItem>())
{
    try
    {
        auto const& catalog = ::Stereo2Spatial::GetApprovedHuggingFaceModelCatalog();
        for (auto const& model : catalog.models)
        {
            auto const item = winrt::make<winrt::Stereo2Spatial::implementation::ApprovedModelCatalogItem>(
                winrt::hstring{model.modelId},
                winrt::hstring{model.displayName},
                ProjectCatalogArchitecture(model.architecture),
                ProjectCatalogOutputMode(model.outputKind),
                model.available);
            m_downloadModelCatalog.Append(item);
            if (model.modelId == catalog.recommendedModelId)
            {
                m_selectedDownloadModel = item;
            }
        }

        if (!m_selectedDownloadModel && m_downloadModelCatalog.Size() > 0)
        {
            m_selectedDownloadModel = m_downloadModelCatalog.GetAt(0);
        }
    }
    catch (...)
    {
        m_downloadModelCatalogError = L"Model downloads are unavailable right now.";
    }
}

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
