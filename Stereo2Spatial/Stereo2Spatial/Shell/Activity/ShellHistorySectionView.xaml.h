#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellHistorySectionView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellHistorySectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellHistorySectionView : ShellHistorySectionViewT<ShellHistorySectionView>
{
    ShellHistorySectionView();
    ~ShellHistorySectionView();

    winrt::Stereo2Spatial::ShellHistorySectionHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellHistorySectionHost const& value);
    void OnHistoryListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnHistoryListViewUnloaded(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRemoveHistoryJobClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

    Microsoft::UI::Xaml::Controls::ListView HistoryListViewElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellHistorySectionHost> m_host;
    winrt::event_token m_hostPropertyChangedToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellHistorySectionView : ShellHistorySectionViewT<ShellHistorySectionView, implementation::ShellHistorySectionView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
