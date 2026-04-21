#pragma once

#include <array>
#include <memory>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Catalog/Models/HistoryJobItem.h"
#include "ShellHistorySectionHost.g.h"

namespace Stereo2Spatial
{
class ShellActivityCommands;
class ShellHistoryListAdapter;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellHistorySectionHost : ShellHistorySectionHostT<ShellHistorySectionHost>
{
    ShellHistorySectionHost() = default;
    ~ShellHistorySectionHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& commands) noexcept;
    void AttachControlAdapter(
        std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> const& controlAdapter) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    bool HasHistoryJobs() const;
    bool IsHistoryEmpty() const;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::HistoryJobItem> HistoryJobs() const;

    void OnHistoryListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnHistoryListViewUnloaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRemoveHistoryJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnClearHistoryClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 3> kHistoryPropertyNames{
        L"HasHistoryJobs",
        L"IsHistoryEmpty",
        L"HistoryJobs",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellActivityCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellHistoryListAdapter> m_controlAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellHistorySectionHost : ShellHistorySectionHostT<ShellHistorySectionHost, implementation::ShellHistorySectionHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
