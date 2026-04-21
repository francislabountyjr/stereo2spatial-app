#include "pch.h"

#include "Shell/Library/ShellLibrarySurfaceHost.h"
#include "ShellLibrarySurfaceHost.g.cpp"

#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Infrastructure/ShellOwnedHostUtilities.h"
#include "Shell/Library/ShellLibraryRootsPaneHost.h"
#include "Shell/Library/ShellLibrarySelectionCardHost.h"
#include "Shell/Library/ShellLibraryTracksPaneHost.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibrarySurfaceHost::~ShellLibrarySurfaceHost()
{
}

void ShellLibrarySurfaceHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommands> const& libraryActionCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> const& libraryMaintenanceCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> const& librarySelectionCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> const& libraryTracksListAdapter,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentPlaybackReadAccess = m_playbackReadAccess.lock();
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentGenerationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const currentMaintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const currentLibraryActionCommands = m_libraryActionCommands.lock();
    auto const currentLibraryMaintenanceCommands = m_libraryMaintenanceCommands.lock();
    auto const currentLibrarySelectionCommands = m_librarySelectionCommands.lock();
    auto const currentLibraryTracksListAdapter = m_libraryTracksListAdapter.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentPlaybackReadAccess == playbackReadAccess &&
        currentCatalogReadAccess == catalogReadAccess &&
        currentConfigurationReadAccess == configurationReadAccess &&
        currentGenerationAssetsReadAccess == generationAssetsReadAccess &&
        currentMaintenanceReadAccess == maintenanceReadAccess &&
        currentLibraryActionCommands == libraryActionCommands &&
        currentLibraryMaintenanceCommands == libraryMaintenanceCommands &&
        currentLibrarySelectionCommands == librarySelectionCommands &&
        currentLibraryTracksListAdapter == libraryTracksListAdapter &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_playbackReadAccess = playbackReadAccess;
    m_catalogReadAccess = catalogReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_generationAssetsReadAccess = generationAssetsReadAccess;
    m_maintenanceReadAccess = maintenanceReadAccess;
    m_libraryActionCommands = libraryActionCommands;
    m_libraryMaintenanceCommands = libraryMaintenanceCommands;
    m_librarySelectionCommands = librarySelectionCommands;
    m_libraryTracksListAdapter = libraryTracksListAdapter;
    m_propertyChangeNotifier = propertyChangeNotifier;
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellLibraryRootsPaneHost,
        winrt::Stereo2Spatial::implementation::ShellLibraryRootsPaneHost>(
        m_libraryRootsPaneHost,
        [catalogReadAccess, maintenanceReadAccess, libraryMaintenanceCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(libraryMaintenanceCommands);
            host.AttachPresentationDependencies(
                catalogReadAccess,
                maintenanceReadAccess,
                propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellLibrarySelectionCardHost,
        winrt::Stereo2Spatial::implementation::ShellLibrarySelectionCardHost>(
        m_librarySelectionCardHost,
        [playbackReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(playbackReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellLibraryTracksPaneHost,
        winrt::Stereo2Spatial::implementation::ShellLibraryTracksPaneHost>(
        m_libraryTracksPaneHost,
        [catalogReadAccess, configurationReadAccess, generationAssetsReadAccess, libraryActionCommands, librarySelectionCommands, libraryTracksListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(libraryActionCommands, librarySelectionCommands);
            host.AttachControlAdapter(libraryTracksListAdapter);
            host.AttachPresentationDependencies(
                catalogReadAccess,
                configurationReadAccess,
                generationAssetsReadAccess,
                propertyChangeNotifier);
        });
    RaiseLibrarySurfacePropertyChanges();
}

winrt::Stereo2Spatial::ShellLibraryRootsPaneHost ShellLibrarySurfaceHost::LibraryRootsPaneHost()
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const maintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const libraryMaintenanceCommands = m_libraryMaintenanceCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellLibraryRootsPaneHost,
        winrt::Stereo2Spatial::implementation::ShellLibraryRootsPaneHost>(
        m_libraryRootsPaneHost,
        [catalogReadAccess, maintenanceReadAccess, libraryMaintenanceCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(libraryMaintenanceCommands);
            host.AttachPresentationDependencies(
                catalogReadAccess,
                maintenanceReadAccess,
                propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellLibrarySelectionCardHost ShellLibrarySurfaceHost::LibrarySelectionCardHost()
{
    auto const playbackReadAccess = m_playbackReadAccess.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellLibrarySelectionCardHost,
        winrt::Stereo2Spatial::implementation::ShellLibrarySelectionCardHost>(
        m_librarySelectionCardHost,
        [playbackReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(playbackReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellLibraryTracksPaneHost ShellLibrarySurfaceHost::LibraryTracksPaneHost()
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const libraryActionCommands = m_libraryActionCommands.lock();
    auto const librarySelectionCommands = m_librarySelectionCommands.lock();
    auto const libraryTracksListAdapter = m_libraryTracksListAdapter.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellLibraryTracksPaneHost,
        winrt::Stereo2Spatial::implementation::ShellLibraryTracksPaneHost>(
        m_libraryTracksPaneHost,
        [catalogReadAccess, configurationReadAccess, generationAssetsReadAccess, libraryActionCommands, librarySelectionCommands, libraryTracksListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(libraryActionCommands, librarySelectionCommands);
            host.AttachControlAdapter(libraryTracksListAdapter);
            host.AttachPresentationDependencies(
                catalogReadAccess,
                configurationReadAccess,
                generationAssetsReadAccess,
                propertyChangeNotifier);
        });
}

std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> ShellLibrarySurfaceHost::LibraryTracksListAdapter() const noexcept
{
    return m_libraryTracksListAdapter.lock();
}

event_token ShellLibrarySurfaceHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellLibrarySurfaceHost::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellLibrarySurfaceHost::RaiseLibrarySurfacePropertyChanges()
{
    for (auto const propertyName : kLibrarySurfacePropertyNames)
    {
        RaisePropertyChanged(propertyName);
    }
}

void ShellLibrarySurfaceHost::RaisePropertyChanged(std::wstring_view propertyName)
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
