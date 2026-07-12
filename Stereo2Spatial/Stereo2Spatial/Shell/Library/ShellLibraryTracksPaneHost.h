#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "ShellLibraryTracksPaneHost.g.h"

namespace Stereo2Spatial
{
class ShellLibraryActionCommands;
class ShellLibrarySelectionCommands;
class ShellLibraryTracksListAdapter;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibraryTracksPaneHost : ShellLibraryTracksPaneHostT<ShellLibraryTracksPaneHost>
{
    ShellLibraryTracksPaneHost() = default;
    ~ShellLibraryTracksPaneHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommands> const& actionCommands,
        std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> const& selectionCommands) noexcept;
    void AttachControlAdapter(
        std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> const& controlAdapter) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring LibraryQueueDefaultsSummary() const;
    winrt::hstring LibrarySelectionSummary() const;
    bool HasLibraryTracks() const;
    bool IsLibraryEmpty() const;
    bool CanClearLibraryTrackSelection() const;
    bool CanQueueSelectedLibraryTracks() const;
    bool CanDeleteSelectedSpatialArtifacts() const;
    bool CanDeleteSelectedBinauralArtifacts() const;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> LibraryTracks() const;

    void OnLibraryTrackListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnLibraryTrackListViewUnloaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args);
    void OnPlayLibraryTrackSourceClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPlayLibraryTrackSpatialClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPlayLibraryTrackBinauralClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPlayLibraryTrackComparisonClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnQueueLibraryTrackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnQueueLibraryTrackSettingsClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnSelectAllLibraryTracksClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnClearLibraryTrackSelectionClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnQueueSelectedLibraryTracksClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnQueueSelectedLibraryTracksSettingsClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnDeleteSelectedSpatialArtifactsClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnDeleteSelectedBinauralArtifactsClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 9> kLibraryTracksPropertyNames{
        L"LibraryQueueDefaultsSummary",
        L"LibrarySelectionSummary",
        L"HasLibraryTracks",
        L"IsLibraryEmpty",
        L"CanClearLibraryTrackSelection",
        L"CanQueueSelectedLibraryTracks",
        L"CanDeleteSelectedSpatialArtifacts",
        L"CanDeleteSelectedBinauralArtifacts",
        L"LibraryTracks",
    };

    [[nodiscard]] ::Stereo2Spatial::ShellCatalogDomainState const* CatalogDomainState() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellConfigurationDomainState const* ConfigurationDomainState() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellGenerationAssetsDomainState const* GenerationAssetsDomainState() const noexcept;
    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellLibraryActionCommands> m_actionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibrarySelectionCommands> m_selectionCommands;
    std::weak_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> m_controlAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_generationAssetsReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibraryTracksPaneHost : ShellLibraryTracksPaneHostT<ShellLibraryTracksPaneHost, implementation::ShellLibraryTracksPaneHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
