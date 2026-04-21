#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "Shell/Playback/PlaybackReadAccess.h"
#include "Shell/Infrastructure/ShellProgressReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "ShellViewSurfaceHost.g.h"

namespace Stereo2Spatial
{
class ShellActivityCommands;
class ShellBehaviorSettingsCommands;
class ShellChromeCommands;
class ShellDiagnosticsCommands;
class ShellGenerationSettingsCommands;
class ShellHistoryListAdapter;
class ShellLibraryActionCommands;
class ShellLibraryMaintenanceCommands;
class ShellLibrarySelectionCommands;
class ShellLibraryTracksListAdapter;
class ShellPlaybackCommands;
class ShellPropertyChangeNotifier;
class ShellThemeCommands;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellActivitySurfaceHost;
struct ShellChromeSurfaceHost;
struct ShellLibrarySurfaceHost;
struct ShellSettingsSurfaceHost;

struct ShellViewSurfaceHost : ShellViewSurfaceHostT<ShellViewSurfaceHost>
{
    ShellViewSurfaceHost() = default;
    ~ShellViewSurfaceHost();

    void AttachDependencies(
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
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Stereo2Spatial::ShellActivitySurfaceHost ActivitySurfaceHost();
    winrt::Stereo2Spatial::ShellChromeSurfaceHost ChromeSurfaceHost();
    winrt::Stereo2Spatial::ShellLibrarySurfaceHost LibrarySurfaceHost();
    winrt::Stereo2Spatial::ShellSettingsSurfaceHost SettingsSurfaceHost();

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 4> kSurfacePropertyNames{
        L"ActivitySurfaceHost",
        L"ChromeSurfaceHost",
        L"LibrarySurfaceHost",
        L"SettingsSurfaceHost",
    };

    void RaiseSurfacePropertyChanges();
    void RaisePropertyChanged(std::wstring_view propertyName);

    std::weak_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_playbackReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_generationAssetsReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_maintenanceReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellProgressReadAccess> m_progressReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellActivityCommands> m_activityCommands;
    std::weak_ptr<::Stereo2Spatial::ShellHistoryListAdapter> m_historyListAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellChromeCommands> m_chromeCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryActionCommands> m_libraryActionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> m_libraryMaintenanceCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> m_librarySelectionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> m_libraryTracksListAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellPlaybackCommands> m_playbackCommands;
    std::weak_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> m_behaviorSettingsCommands;
    std::weak_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> m_diagnosticsCommands;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> m_generationSettingsCommands;
    std::weak_ptr<::Stereo2Spatial::ShellThemeCommands> m_themeCommands;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Stereo2Spatial::ShellActivitySurfaceHost m_activitySurfaceHost{nullptr};
    winrt::Stereo2Spatial::ShellChromeSurfaceHost m_chromeSurfaceHost{nullptr};
    winrt::Stereo2Spatial::ShellLibrarySurfaceHost m_librarySurfaceHost{nullptr};
    winrt::Stereo2Spatial::ShellSettingsSurfaceHost m_settingsSurfaceHost{nullptr};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellViewSurfaceHost : ShellViewSurfaceHostT<ShellViewSurfaceHost, implementation::ShellViewSurfaceHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
