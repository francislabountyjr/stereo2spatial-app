#include "pch.h"

#include "Shell/Library/ShellLibraryTracksPaneHost.h"
#include "ShellLibraryTracksPaneHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibraryTracksPaneHost::~ShellLibraryTracksPaneHost()
{
    DetachPropertyChangeNotifier();
}

void ShellLibraryTracksPaneHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommands> const& actionCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> const& selectionCommands) noexcept
{
    if (m_actionCommands.lock() == actionCommands &&
        m_selectionCommands.lock() == selectionCommands)
    {
        return;
    }

    m_actionCommands = actionCommands;
    m_selectionCommands = selectionCommands;
}

void ShellLibraryTracksPaneHost::AttachControlAdapter(
    std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> const& controlAdapter) noexcept
{
    if (m_controlAdapter.lock() == controlAdapter)
    {
        return;
    }

    m_controlAdapter = controlAdapter;
}

void ShellLibraryTracksPaneHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentGenerationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentCatalogReadAccess == catalogReadAccess &&
        currentConfigurationReadAccess == configurationReadAccess &&
        currentGenerationAssetsReadAccess == generationAssetsReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_catalogReadAccess = catalogReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_generationAssetsReadAccess = generationAssetsReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kLibraryTracksPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kLibraryTracksPropertyNames);
}

::Stereo2Spatial::ShellCatalogDomainState const* ShellLibraryTracksPaneHost::CatalogDomainState() const noexcept
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        return catalogReadAccess->CatalogDomainState();
    }

    return nullptr;
}

::Stereo2Spatial::ShellConfigurationDomainState const* ShellLibraryTracksPaneHost::ConfigurationDomainState() const noexcept
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        return configurationReadAccess->ConfigurationDomainState();
    }

    return nullptr;
}

::Stereo2Spatial::ShellGenerationAssetsDomainState const* ShellLibraryTracksPaneHost::GenerationAssetsDomainState() const noexcept
{
    if (auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock())
    {
        return generationAssetsReadAccess->GenerationAssetsDomainState();
    }

    return nullptr;
}

event_token ShellLibraryTracksPaneHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellLibraryTracksPaneHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellLibraryTracksPaneHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
