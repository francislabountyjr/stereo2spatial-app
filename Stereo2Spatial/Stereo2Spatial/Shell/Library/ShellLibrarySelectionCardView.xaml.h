#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellLibrarySelectionCardView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellLibrarySelectionCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibrarySelectionCardView : ShellLibrarySelectionCardViewT<ShellLibrarySelectionCardView>
{
    ShellLibrarySelectionCardView();

    winrt::Stereo2Spatial::ShellLibrarySelectionCardHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellLibrarySelectionCardHost const& value);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellLibrarySelectionCardHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibrarySelectionCardView : ShellLibrarySelectionCardViewT<ShellLibrarySelectionCardView, implementation::ShellLibrarySelectionCardView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
