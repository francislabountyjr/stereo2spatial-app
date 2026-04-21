#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellQueueSectionView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellQueueSectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellQueueSectionView : ShellQueueSectionViewT<ShellQueueSectionView>
{
    ShellQueueSectionView();
    ~ShellQueueSectionView();

    winrt::Stereo2Spatial::ShellQueueSectionHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellQueueSectionHost const& value);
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

    Microsoft::UI::Xaml::Controls::ListView LibraryQueueListViewElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellQueueSectionHost> m_host;
    winrt::event_token m_hostPropertyChangedToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellQueueSectionView : ShellQueueSectionViewT<ShellQueueSectionView, implementation::ShellQueueSectionView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
