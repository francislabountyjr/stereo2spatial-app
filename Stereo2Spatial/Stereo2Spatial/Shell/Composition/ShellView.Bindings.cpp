#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Navigation/ShellChromeCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Composition/ShellViewSurfaceHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
Microsoft::UI::Xaml::UIElement ShellView::TitleBarElement()
{
    return AppTitleBar();
}

winrt::Stereo2Spatial::ShellViewSurfaceHost ShellView::SurfaceHost()
{
    if (!m_surfaceHost)
    {
        m_surfaceHost = winrt::make<winrt::Stereo2Spatial::implementation::ShellViewSurfaceHost>();
    }

    if (m_shellSectionReadAccess &&
        m_shellPlaybackReadAccess &&
        m_shellConfigurationReadAccess &&
        m_shellCatalogReadAccess &&
        m_shellGenerationAssetsReadAccess &&
        m_shellMaintenanceReadAccess &&
        m_shellProgressReadAccess &&
        m_shellActivityCommands &&
        m_shellHistoryListAdapter &&
        m_shellChromeCommands &&
        m_shellLibraryActionCommands &&
        m_shellLibraryMaintenanceCommands &&
        m_shellLibrarySelectionCommands &&
        m_shellLibraryTracksListAdapter &&
        m_shellPlaybackCommands &&
        m_shellBehaviorSettingsCommands &&
        m_shellDiagnosticsCommands &&
        m_shellGenerationSettingsCommands &&
        m_shellThemeCommands &&
        m_shellPropertyChangeNotifier)
    {
        winrt::get_self<winrt::Stereo2Spatial::implementation::ShellViewSurfaceHost>(m_surfaceHost)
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

    return m_surfaceHost;
}

event_token ShellView::PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}
} // namespace winrt::Stereo2Spatial::implementation
