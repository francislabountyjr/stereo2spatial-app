#include "pch.h"

#include "Shell/Playback/ShellPlaybackBarHost.h"

#include "Shell/Playback/PlaybackCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
void ShellPlaybackBarHost::OnPreviousTrackClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->PlayPreviousTrack();
    }
}

void ShellPlaybackBarHost::OnPausePlaybackClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->PausePlayback();
    }
}

void ShellPlaybackBarHost::OnResumePlaybackClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->ResumePlayback();
    }
}

void ShellPlaybackBarHost::OnStopPlaybackClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->StopPlayback();
    }
}

void ShellPlaybackBarHost::OnNextTrackClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->PlayNextTrack();
    }
}

void ShellPlaybackBarHost::OnSwapComparisonSidesClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->SwapPlaybackComparisonRoute();
    }
}

void ShellPlaybackBarHost::OnPlaybackSeekValueChanged(
    IInspectable const&,
    Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->SeekPlayback(args.NewValue());
    }
}

void ShellPlaybackBarHost::OnComparisonLeftVolumeValueChanged(
    IInspectable const&,
    Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->SetComparisonLeftVolume(args.NewValue());
    }
}

void ShellPlaybackBarHost::OnComparisonRightVolumeValueChanged(
    IInspectable const&,
    Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->SetComparisonRightVolume(args.NewValue());
    }
}

void ShellPlaybackBarHost::OnPlaybackVolumeValueChanged(
    IInspectable const&,
    Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
{
    if (auto const playbackCommands = m_playbackCommands.lock())
    {
        playbackCommands->SetPlaybackVolume(args.NewValue());
    }
}
} // namespace winrt::Stereo2Spatial::implementation
