#include "pch.h"
#include "Shell/Playback/ShellPlaybackBarView.xaml.h"
#if __has_include("ShellPlaybackBarView.g.cpp")
#include "ShellPlaybackBarView.g.cpp"
#endif

#include "Shell/Playback/ShellPlaybackBarHost.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellPlaybackBarView::ShellPlaybackBarView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellPlaybackBarHost ShellPlaybackBarView::Host() const
{
    return m_host.get();
}

void ShellPlaybackBarView::Host(winrt::Stereo2Spatial::ShellPlaybackBarHost const& value)
{
    auto const currentHost = m_host.get();
    if (currentHost == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

event_token ShellPlaybackBarView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellPlaybackBarView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::Slider ShellPlaybackBarView::PlaybackSeekSliderElement()
{
    return PlaybackSeekSlider();
}

Microsoft::UI::Xaml::Controls::Slider ShellPlaybackBarView::PlaybackVolumeSliderElement()
{
    return PlaybackVolumeSlider();
}

void ShellPlaybackBarView::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(
        *this,
        Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
