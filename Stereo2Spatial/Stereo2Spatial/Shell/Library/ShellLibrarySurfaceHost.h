#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "Shell/Playback/PlaybackReadAccess.h"
#include "ShellLibrarySurfaceHost.g.h"

namespace Stereo2Spatial
{
class ShellLibraryActionCommands;
class ShellLibraryMaintenanceCommands;
class ShellLibrarySelectionCommands;
class ShellLibraryTracksListAdapter;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibraryRootsPaneHost;
struct ShellLibrarySelectionCardHost;
struct ShellLibraryTracksPaneHost;

struct ShellLibrarySurfaceHost : ShellLibrarySurfaceHostT<ShellLibrarySurfaceHost>
{
    ShellLibrarySurfaceHost() = default;
    ~ShellLibrarySurfaceHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommands> const& libraryActionCommands,
        std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> const& libraryMaintenanceCommands,
        std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> const& librarySelectionCommands,
        std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> const& libraryTracksListAdapter,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Stereo2Spatial::ShellLibraryRootsPaneHost LibraryRootsPaneHost();
    winrt::Stereo2Spatial::ShellLibrarySelectionCardHost LibrarySelectionCardHost();
    winrt::Stereo2Spatial::ShellLibraryTracksPaneHost LibraryTracksPaneHost();
    [[nodiscard]] std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> LibraryTracksListAdapter() const noexcept;

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 3> kLibrarySurfacePropertyNames{
        L"LibraryRootsPaneHost",
        L"LibrarySelectionCardHost",
        L"LibraryTracksPaneHost",
    };

    void RaiseLibrarySurfacePropertyChanges();
    void RaisePropertyChanged(std::wstring_view propertyName);

    std::weak_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_playbackReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_generationAssetsReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_maintenanceReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryActionCommands> m_libraryActionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> m_libraryMaintenanceCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> m_librarySelectionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> m_libraryTracksListAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Stereo2Spatial::ShellLibraryRootsPaneHost m_libraryRootsPaneHost{nullptr};
    winrt::Stereo2Spatial::ShellLibrarySelectionCardHost m_librarySelectionCardHost{nullptr};
    winrt::Stereo2Spatial::ShellLibraryTracksPaneHost m_libraryTracksPaneHost{nullptr};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibrarySurfaceHost : ShellLibrarySurfaceHostT<ShellLibrarySurfaceHost, implementation::ShellLibrarySurfaceHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
