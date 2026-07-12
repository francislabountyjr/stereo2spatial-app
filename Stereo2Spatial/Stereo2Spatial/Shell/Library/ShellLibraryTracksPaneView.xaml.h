#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellLibraryTracksPaneView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellLibraryTracksPaneHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibraryTracksPaneView : ShellLibraryTracksPaneViewT<ShellLibraryTracksPaneView>
{
    ShellLibraryTracksPaneView();

    winrt::Stereo2Spatial::ShellLibraryTracksPaneHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellLibraryTracksPaneHost const& value);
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

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

    Microsoft::UI::Xaml::Controls::ListView LibraryTrackListViewElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellLibraryTracksPaneHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibraryTracksPaneView : ShellLibraryTracksPaneViewT<ShellLibraryTracksPaneView, implementation::ShellLibraryTracksPaneView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
