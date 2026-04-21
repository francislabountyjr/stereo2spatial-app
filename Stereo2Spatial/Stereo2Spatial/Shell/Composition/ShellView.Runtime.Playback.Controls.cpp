#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigurePlaybackRuntimeServiceSeekAndComparisonControls(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService);
}

namespace winrt::Stereo2Spatial::implementation
{
void ConfigurePlaybackRuntimeServiceControls(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService)
{
    services.pauseNative =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            service->Pause();
        }
    };
    services.pauseManaged =
        [managedPlaybackService]()
    {
        if (auto* const service = managedPlaybackService())
        {
            service->Pause();
        }
    };
    services.resumeNative =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            service->Resume();
        }
    };
    services.resumeManaged =
        [managedPlaybackService]()
    {
        if (auto* const service = managedPlaybackService())
        {
            service->Resume();
        }
    };
    services.stopNative =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            service->Stop();
        }
    };
    services.stopManaged =
        [managedPlaybackService]()
    {
        if (auto* const service = managedPlaybackService())
        {
            service->Stop();
        }
    };
    ConfigurePlaybackRuntimeServiceSeekAndComparisonControls(
        services,
        nativePlaybackService,
        managedPlaybackService);
}
} // namespace winrt::Stereo2Spatial::implementation
