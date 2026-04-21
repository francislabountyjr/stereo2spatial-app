#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Workers/BrokeredNativePlaybackService.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::BrokeredNativePlaybackService& ShellView::PlaybackService()
{
    if (!m_playbackDomainState.playbackService)
    {
        m_playbackDomainState.playbackService =
            std::make_unique<::Stereo2Spatial::BrokeredNativePlaybackService>();
        m_playbackDomainState.playbackService->SetVolume(
            m_playbackDomainState.playbackCoordinator.State().volumePercent / 100.0);
        m_playbackDomainState.playbackService->SetComparisonChannelVolumes(
            m_playbackDomainState.playbackCoordinator.State().comparisonLeftVolumePercent / 100.0,
            m_playbackDomainState.playbackCoordinator.State().comparisonRightVolumePercent / 100.0);
    }

    return *m_playbackDomainState.playbackService;
}

::Stereo2Spatial::WindowsMediaPlaybackService& ShellView::ManagedPlaybackService()
{
    if (!m_playbackDomainState.managedPlaybackService)
    {
        m_playbackDomainState.managedPlaybackService =
            std::make_unique<::Stereo2Spatial::WindowsMediaPlaybackService>(DispatcherQueue());
        m_playbackDomainState.managedPlaybackService->SetVolume(
            m_playbackDomainState.playbackCoordinator.State().volumePercent / 100.0);
    }

    return *m_playbackDomainState.managedPlaybackService;
}
} // namespace winrt::Stereo2Spatial::implementation
