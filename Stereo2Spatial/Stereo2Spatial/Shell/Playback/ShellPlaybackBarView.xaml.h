#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>

#include "ShellPlaybackBarView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellPlaybackBarHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellPlaybackBarView : ShellPlaybackBarViewT<ShellPlaybackBarView>
{
    ShellPlaybackBarView();

    winrt::Stereo2Spatial::ShellPlaybackBarHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellPlaybackBarHost const& value);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

    Microsoft::UI::Xaml::Controls::Slider PlaybackSeekSliderElement();
    Microsoft::UI::Xaml::Controls::Slider PlaybackVolumeSliderElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellPlaybackBarHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellPlaybackBarView : ShellPlaybackBarViewT<ShellPlaybackBarView, implementation::ShellPlaybackBarView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
