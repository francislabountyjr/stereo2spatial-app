#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Playback/PlaybackReadAccess.h"
#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Theme/ThemeVisualProbeAdapter.h"
#include "Shell/Navigation/ShellChromeCommands.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Maintenance/ShellMaintenanceCommands.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "Shell/Navigation/ShellNavigationAdapter.h"
#include "Shell/Infrastructure/ShellProgressReadAccess.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Composition/ShellViewSurfaceHost.h"
#include "App/State/StateRootIsolation.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::InitializeShellStateStorageAndReadAccess()
{
    m_configurationDomainState.stateRootPath =
        ::Stereo2Spatial::ResolveStateRootPath(::Stereo2Spatial::GetLaunchOverrides());
    m_configurationDomainState.managedModelsPath =
        m_configurationDomainState.stateRootPath + L"\\models";
    m_configurationDomainState.hrtfAssetsPath =
        m_configurationDomainState.stateRootPath + L"\\hrtfs";
    m_configurationDomainState.outputsPath =
        m_configurationDomainState.stateRootPath + L"\\outputs";
    m_configurationDomainState.logsPath =
        m_configurationDomainState.stateRootPath + L"\\logs";
    LoadPersistedSettings();

    if (!m_shellSectionReadAccess)
    {
        m_shellSectionReadAccess = std::make_shared<::Stereo2Spatial::ShellSectionReadAccess>();
    }
    m_shellSectionReadAccess->Attach(&m_currentSection);
    if (!m_shellPlaybackReadAccess)
    {
        m_shellPlaybackReadAccess = std::make_shared<::Stereo2Spatial::ShellPlaybackReadAccess>();
    }
    m_shellPlaybackReadAccess->Attach(&m_playbackDomainState.playbackPanePresentationState);
    if (!m_playbackDomainState.progressInteractionState)
    {
        m_playbackDomainState.progressInteractionState =
            std::make_shared<::Stereo2Spatial::ShellProgressInteractionState>();
    }
    if (!m_shellProgressReadAccess)
    {
        m_shellProgressReadAccess = std::make_shared<::Stereo2Spatial::ShellProgressReadAccess>();
    }
    m_shellProgressReadAccess->Attach(m_playbackDomainState.progressInteractionState);
    if (!m_shellConfigurationReadAccess)
    {
        m_shellConfigurationReadAccess = std::make_shared<::Stereo2Spatial::ShellConfigurationReadAccess>();
    }
    m_shellConfigurationReadAccess->Attach(&m_configurationDomainState);
    if (!m_shellCatalogReadAccess)
    {
        m_shellCatalogReadAccess = std::make_shared<::Stereo2Spatial::ShellCatalogReadAccess>();
    }
    m_shellCatalogReadAccess->Attach(&m_catalogDomainState);
    if (!m_shellGenerationAssetsReadAccess)
    {
        m_shellGenerationAssetsReadAccess = std::make_shared<::Stereo2Spatial::ShellGenerationAssetsReadAccess>();
    }
    m_shellGenerationAssetsReadAccess->Attach(&m_generationAssetsDomainState);
    if (!m_shellMaintenanceReadAccess)
    {
        m_shellMaintenanceReadAccess = std::make_shared<::Stereo2Spatial::ShellMaintenanceReadAccess>();
    }
    m_shellMaintenanceReadAccess->Attach(&m_maintenanceOperationState);
}

void ShellView::InitializeShellCommandAdapters()
{
    if (!m_shellNavigationAdapter)
    {
        m_shellNavigationAdapter = std::make_shared<::Stereo2Spatial::ShellNavigationAdapter>();
    }
    m_shellNavigationAdapter->Attach(
        ShellNavigationView(),
        LibraryNavItem());

    if (!m_shellActivityCommands)
    {
        m_shellActivityCommands = std::make_shared<::Stereo2Spatial::ShellActivityCommandAdapter>();
    }
    if (!m_shellChromeCommands)
    {
        m_shellChromeCommands = std::make_shared<::Stereo2Spatial::ShellChromeCommandAdapter>();
    }
    if (!m_shellBehaviorSettingsCommands)
    {
        m_shellBehaviorSettingsCommands = std::make_shared<::Stereo2Spatial::ShellBehaviorSettingsCommandAdapter>();
    }
    if (!m_shellDiagnosticsCommands)
    {
        m_shellDiagnosticsCommands = std::make_shared<::Stereo2Spatial::ShellDiagnosticsCommandAdapter>();
    }
    if (!m_shellGenerationSettingsCommands)
    {
        m_shellGenerationSettingsCommands = std::make_shared<::Stereo2Spatial::ShellGenerationSettingsCommandAdapter>();
    }
    if (!m_shellLibraryActionCommands)
    {
        m_shellLibraryActionCommands = std::make_shared<::Stereo2Spatial::ShellLibraryActionCommandAdapter>();
    }
    if (!m_shellLibrarySelectionCommands)
    {
        m_shellLibrarySelectionCommands = std::make_shared<::Stereo2Spatial::ShellLibrarySelectionCommandAdapter>();
    }
    if (!m_shellLibraryTracksListAdapter)
    {
        m_shellLibraryTracksListAdapter = std::make_shared<::Stereo2Spatial::ShellLibraryTracksListAdapter>();
    }
    if (!m_shellPlaybackCommands)
    {
        m_shellPlaybackCommands = std::make_shared<::Stereo2Spatial::ShellPlaybackCommandAdapter>();
    }
    if (!m_shellThemeCommands)
    {
        m_shellThemeCommands = std::make_shared<::Stereo2Spatial::ShellThemeCommandAdapter>();
    }
    if (!m_shellLibraryMaintenanceCommands)
    {
        m_shellLibraryMaintenanceCommands =
            std::make_shared<::Stereo2Spatial::ShellLibraryMaintenanceCommandAdapter>();
    }
    if (!m_shellHistoryListAdapter)
    {
        m_shellHistoryListAdapter =
            std::make_shared<::Stereo2Spatial::ShellHistoryListAdapter>();
    }
    if (!m_shellPropertyChangeNotifier)
    {
        m_shellPropertyChangeNotifier =
            std::make_shared<::Stereo2Spatial::ShellPropertyChangeNotifier>();
    }
    if (!m_shellThemeVisualProbeAdapter)
    {
        m_shellThemeVisualProbeAdapter =
            std::make_shared<::Stereo2Spatial::ShellThemeVisualProbeAdapter>();
    }

    m_shellHistoryListAdapter->AttachCommands(m_shellActivityCommands);
    m_shellThemeVisualProbeAdapter->AttachDependencies(
        m_shellSectionReadAccess,
        m_shellConfigurationReadAccess,
        m_shellCatalogReadAccess);
}

void ShellView::AttachShellSurfaceHostDependencies()
{
    auto const surfaceHost = SurfaceHost();
    winrt::get_self<winrt::Stereo2Spatial::implementation::ShellViewSurfaceHost>(surfaceHost)
        ->AttachDependencies(
            m_shellSectionReadAccess,
            m_shellPlaybackReadAccess,
            m_shellConfigurationReadAccess,
            m_shellCatalogReadAccess,
            m_shellGenerationAssetsReadAccess,
            m_shellMaintenanceReadAccess,
            m_shellProgressReadAccess,
            m_shellActivityCommands,
            m_shellHistoryListAdapter,
            m_shellChromeCommands,
            m_shellLibraryActionCommands,
            m_shellLibraryMaintenanceCommands,
            m_shellLibrarySelectionCommands,
            m_shellLibraryTracksListAdapter,
            m_shellPlaybackCommands,
            m_shellBehaviorSettingsCommands,
            m_shellDiagnosticsCommands,
            m_shellGenerationSettingsCommands,
            m_shellThemeCommands,
            m_shellPropertyChangeNotifier);
}
} // namespace winrt::Stereo2Spatial::implementation
