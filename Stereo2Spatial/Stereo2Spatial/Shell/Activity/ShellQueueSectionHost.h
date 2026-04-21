#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Catalog/Models/LibraryQueueItem.h"
#include "ShellQueueSectionHost.g.h"

namespace Stereo2Spatial
{
class ShellActivityCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellQueueSectionHost : ShellQueueSectionHostT<ShellQueueSectionHost>
{
    ShellQueueSectionHost() = default;
    ~ShellQueueSectionHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    bool HasLibraryQueue() const;
    bool IsLibraryQueueEmpty() const;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> LibraryQueue() const;

    void OnLibraryQueueListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPrioritizeQueueJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnCancelQueueJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRetryQueueJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRemoveQueueJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 3> kQueuePropertyNames{
        L"HasLibraryQueue",
        L"IsLibraryQueueEmpty",
        L"LibraryQueue",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellActivityCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellQueueSectionHost : ShellQueueSectionHostT<ShellQueueSectionHost, implementation::ShellQueueSectionHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
