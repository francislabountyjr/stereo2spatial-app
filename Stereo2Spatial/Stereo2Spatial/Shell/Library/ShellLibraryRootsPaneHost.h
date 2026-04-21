#pragma once

#include <array>
#include <memory>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Catalog/Models/LibraryRootItem.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "ShellLibraryRootsPaneHost.g.h"

namespace Stereo2Spatial
{
class ShellLibraryMaintenanceCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibraryRootsPaneHost : ShellLibraryRootsPaneHostT<ShellLibraryRootsPaneHost>
{
    ShellLibraryRootsPaneHost() = default;
    ~ShellLibraryRootsPaneHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryRootItem> LibraryRoots() const;
    bool HasLibraryRoots() const;
    bool IsLibraryRootsEmpty() const;
    bool CanCancelLibraryImport() const;
    bool CanCancelLibraryRescan() const;
    void StartImportLibraryRoot();
    void StartRescanLibrary();
    void RemoveLibraryRoot(std::wstring rootPath, std::wstring displayName);

    void OnAddLibraryFolderClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnCancelImportLibraryRootClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRescanLibraryClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnCancelRescanLibraryClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRemoveLibraryRootClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 5> kLibraryRootsPropertyNames{
        L"LibraryRoots",
        L"HasLibraryRoots",
        L"IsLibraryRootsEmpty",
        L"CanCancelLibraryImport",
        L"CanCancelLibraryRescan",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_maintenanceReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibraryRootsPaneHost : ShellLibraryRootsPaneHostT<ShellLibraryRootsPaneHost, implementation::ShellLibraryRootsPaneHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
