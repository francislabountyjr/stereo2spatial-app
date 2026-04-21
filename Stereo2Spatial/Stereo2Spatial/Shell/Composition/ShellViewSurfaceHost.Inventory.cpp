#include "pch.h"

#include "Shell/Composition/ShellViewSurfaceHost.h"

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
winrt::Stereo2Spatial::ShellActivitySurfaceHost ShellViewSurfaceHost::ActivitySurfaceHost()
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const activityCommands = m_activityCommands.lock();
    auto const historyListAdapter = m_historyListAdapter.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellActivitySurfaceHost,
        winrt::Stereo2Spatial::implementation::ShellActivitySurfaceHost>(
        m_activitySurfaceHost,
        [catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellChromeSurfaceHost ShellViewSurfaceHost::ChromeSurfaceHost()
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const playbackReadAccess = m_playbackReadAccess.lock();
    auto const progressReadAccess = m_progressReadAccess.lock();
    auto const chromeCommands = m_chromeCommands.lock();
    auto const playbackCommands = m_playbackCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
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
}

winrt::Stereo2Spatial::ShellLibrarySurfaceHost ShellViewSurfaceHost::LibrarySurfaceHost()
{
    auto const playbackReadAccess = m_playbackReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const maintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const libraryActionCommands = m_libraryActionCommands.lock();
    auto const libraryMaintenanceCommands = m_libraryMaintenanceCommands.lock();
    auto const librarySelectionCommands = m_librarySelectionCommands.lock();
    auto const libraryTracksListAdapter = m_libraryTracksListAdapter.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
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
}

winrt::Stereo2Spatial::ShellSettingsSurfaceHost ShellViewSurfaceHost::SettingsSurfaceHost()
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const generationAssetsReadAccess = m_generationAssetsReadAccess.lock();
    auto const maintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const behaviorSettingsCommands = m_behaviorSettingsCommands.lock();
    auto const diagnosticsCommands = m_diagnosticsCommands.lock();
    auto const generationSettingsCommands = m_generationSettingsCommands.lock();
    auto const themeCommands = m_themeCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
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
}
} // namespace winrt::Stereo2Spatial::implementation
