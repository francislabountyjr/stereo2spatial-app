#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellLibraryRootsPaneView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellLibraryRootsPaneHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibraryRootsPaneView : ShellLibraryRootsPaneViewT<ShellLibraryRootsPaneView>
{
    ShellLibraryRootsPaneView();

    winrt::Stereo2Spatial::ShellLibraryRootsPaneHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellLibraryRootsPaneHost const& value);
    void OnRemoveLibraryRootClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellLibraryRootsPaneHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibraryRootsPaneView : ShellLibraryRootsPaneViewT<ShellLibraryRootsPaneView, implementation::ShellLibraryRootsPaneView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
