#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigurePlaybackRuntimeServiceSeekAndComparisonControls(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService)
{
    services.seekNative =
        [nativePlaybackService](double const positionSeconds)
    {
        if (auto* const service = nativePlaybackService())
        {
            service->SeekToSeconds(positionSeconds);
        }
    };
    services.seekManaged =
        [managedPlaybackService](double const positionSeconds)
    {
        if (auto* const service = managedPlaybackService())
        {
            service->SeekToSeconds(positionSeconds);
        }
    };
    services.swapNativeComparisonSides =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            service->SwapComparisonSides();
        }
    };
}
} // namespace winrt::Stereo2Spatial::implementation
