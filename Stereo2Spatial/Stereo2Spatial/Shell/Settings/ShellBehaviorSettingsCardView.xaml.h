#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellBehaviorSettingsCardView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellBehaviorSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellBehaviorSettingsCardView : ShellBehaviorSettingsCardViewT<ShellBehaviorSettingsCardView>
{
    ShellBehaviorSettingsCardView();

    winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost const& value);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellBehaviorSettingsCardView : ShellBehaviorSettingsCardViewT<ShellBehaviorSettingsCardView, implementation::ShellBehaviorSettingsCardView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
