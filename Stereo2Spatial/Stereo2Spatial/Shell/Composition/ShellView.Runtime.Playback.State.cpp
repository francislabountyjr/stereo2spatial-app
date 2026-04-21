#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigurePlaybackRuntimeServiceStateQueries(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService)
{
    services.nativePlaying =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            return service->IsPlaying();
        }

        return false;
    };
    services.nativePaused =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            return service->IsPaused();
        }

        return false;
    };
    services.managedPlaying =
        [managedPlaybackService]()
    {
        if (auto* const service = managedPlaybackService())
        {
            return service->IsPlaying();
        }

        return false;
    };
    services.managedPaused =
        [managedPlaybackService]()
    {
        if (auto* const service = managedPlaybackService())
        {
            return service->IsPaused();
        }

        return false;
    };
    services.nativeComparisonPlaybackActive =
        [nativePlaybackService]()
    {
        if (auto* const service = nativePlaybackService())
        {
            return service->IsComparisonPlaybackActive();
        }

        return false;
    };
}
} // namespace winrt::Stereo2Spatial::implementation
