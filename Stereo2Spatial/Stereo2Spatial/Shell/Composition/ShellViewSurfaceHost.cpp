#include "pch.h"

#include "Shell/Composition/ShellViewSurfaceHost.h"
#include "ShellViewSurfaceHost.g.cpp"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Navigation/ShellChromeCommands.h"
#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Infrastructure/ShellOwnedHostUtilities.h"
#include "Shell/Activity/ShellActivitySurfaceHost.h"
#include "Shell/Composition/ShellChromeSurfaceHost.h"
#include "Shell/Library/ShellLibrarySurfaceHost.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Settings/ShellSettingsSurfaceHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellViewSurfaceHost::~ShellViewSurfaceHost()
{
}

void ShellViewSurfaceHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> const& progressReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& activityCommands,
    std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> const& historyListAdapter,
    std::shared_ptr<::Stereo2Spatial::ShellChromeCommands> const& chromeCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommands> const& libraryActionCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> const& libraryMaintenanceCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> const& librarySelectionCommands,
    std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> const& libraryTracksListAdapter,
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommands> const& playbackCommands,
    std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> const& behaviorSettingsCommands,
    std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> const& diagnosticsCommands,
    std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> const& generationSettingsCommands,
    std::shared_ptr<::Stereo2Spatial::ShellThemeCommands> const& themeCommands,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentSectionReadAccess = m_sectionReadAccess.lock();
    auto const currentPlaybackReadAccess = m_playbackReadAccess.lock();
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentGenerationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const currentMaintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const currentProgressReadAccess = m_progressReadAccess.lock();
    auto const currentActivityCommands = m_activityCommands.lock();
    auto const currentHistoryListAdapter = m_historyListAdapter.lock();
    auto const currentChromeCommands = m_chromeCommands.lock();
    auto const currentLibraryActionCommands = m_libraryActionCommands.lock();
    auto const currentLibraryMaintenanceCommands = m_libraryMaintenanceCommands.lock();
    auto const currentLibrarySelectionCommands = m_librarySelectionCommands.lock();
    auto const currentLibraryTracksListAdapter = m_libraryTracksListAdapter.lock();
    auto const currentPlaybackCommands = m_playbackCommands.lock();
    auto const currentBehaviorSettingsCommands = m_behaviorSettingsCommands.lock();
    auto const currentDiagnosticsCommands = m_diagnosticsCommands.lock();
    auto const currentGenerationSettingsCommands = m_generationSettingsCommands.lock();
    auto const currentThemeCommands = m_themeCommands.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentSectionReadAccess == sectionReadAccess &&
        currentPlaybackReadAccess == playbackReadAccess &&
        currentConfigurationReadAccess == configurationReadAccess &&
        currentCatalogReadAccess == catalogReadAccess &&
        currentGenerationAssetsReadAccess == generationAssetsReadAccess &&
        currentMaintenanceReadAccess == maintenanceReadAccess &&
        currentProgressReadAccess == progressReadAccess &&
        currentActivityCommands == activityCommands &&
        currentHistoryListAdapter == historyListAdapter &&
        currentChromeCommands == chromeCommands &&
        currentLibraryActionCommands == libraryActionCommands &&
        currentLibraryMaintenanceCommands == libraryMaintenanceCommands &&
        currentLibrarySelectionCommands == librarySelectionCommands &&
        currentLibraryTracksListAdapter == libraryTracksListAdapter &&
        currentPlaybackCommands == playbackCommands &&
        currentBehaviorSettingsCommands == behaviorSettingsCommands &&
        currentDiagnosticsCommands == diagnosticsCommands &&
        currentGenerationSettingsCommands == generationSettingsCommands &&
        currentThemeCommands == themeCommands &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_sectionReadAccess = sectionReadAccess;
    m_playbackReadAccess = playbackReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_catalogReadAccess = catalogReadAccess;
    m_generationAssetsReadAccess = generationAssetsReadAccess;
    m_maintenanceReadAccess = maintenanceReadAccess;
    m_progressReadAccess = progressReadAccess;
    m_activityCommands = activityCommands;
    m_historyListAdapter = historyListAdapter;
    m_chromeCommands = chromeCommands;
    m_libraryActionCommands = libraryActionCommands;
    m_libraryMaintenanceCommands = libraryMaintenanceCommands;
    m_librarySelectionCommands = librarySelectionCommands;
    m_libraryTracksListAdapter = libraryTracksListAdapter;
    m_playbackCommands = playbackCommands;
    m_behaviorSettingsCommands = behaviorSettingsCommands;
    m_diagnosticsCommands = diagnosticsCommands;
    m_generationSettingsCommands = generationSettingsCommands;
    m_themeCommands = themeCommands;
    m_propertyChangeNotifier = propertyChangeNotifier;
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellActivitySurfaceHost,
        winrt::Stereo2Spatial::implementation::ShellActivitySurfaceHost>(
        m_activitySurfaceHost,
        [catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellChromeSurfaceHost,
        winrt::Stereo2Spatial::implementation::ShellChromeSurfaceHost>(
        m_chromeSurfaceHost,
        [sectionReadAccess, playbackReadAccess, progressReadAccess, chromeCommands, playbackCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(
                sectionReadAccess,
                playbackReadAccess,
                progressReadAccess,
                chromeCommands,
                playbackCommands,
                propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellLibrarySurfaceHost,
        winrt::Stereo2Spatial::implementation::ShellLibrarySurfaceHost>(
        m_librarySurfaceHost,
        [playbackReadAccess, catalogReadAccess, configurationReadAccess, generationAssetsReadAccess, maintenanceReadAccess, libraryActionCommands, libraryMaintenanceCommands, librarySelectionCommands, libraryTracksListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(
                playbackReadAccess,
                catalogReadAccess,
                configurationReadAccess,
                generationAssetsReadAccess,
                maintenanceReadAccess,
                libraryActionCommands,
                libraryMaintenanceCommands,
                librarySelectionCommands,
                libraryTracksListAdapter,
                propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellSettingsSurfaceHost,
        winrt::Stereo2Spatial::implementation::ShellSettingsSurfaceHost>(
        m_settingsSurfaceHost,
        [sectionReadAccess, configurationReadAccess, catalogReadAccess, generationAssetsReadAccess, maintenanceReadAccess, behaviorSettingsCommands, diagnosticsCommands, generationSettingsCommands, themeCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(
                sectionReadAccess,
                configurationReadAccess,
                catalogReadAccess,
                generationAssetsReadAccess,
                maintenanceReadAccess,
                behaviorSettingsCommands,
                diagnosticsCommands,
                generationSettingsCommands,
                themeCommands,
                propertyChangeNotifier);
        });

    RaiseSurfacePropertyChanges();
}

event_token ShellViewSurfaceHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellViewSurfaceHost::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellViewSurfaceHost::RaiseSurfacePropertyChanges()
{
    for (auto const propertyName : kSurfacePropertyNames)
    {
        RaisePropertyChanged(propertyName);
    }
}

void ShellViewSurfaceHost::RaisePropertyChanged(std::wstring_view propertyName)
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
