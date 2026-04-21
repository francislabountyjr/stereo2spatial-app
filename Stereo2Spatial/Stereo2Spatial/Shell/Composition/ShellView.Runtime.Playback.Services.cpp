#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigurePlaybackRuntimeServiceControls(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService);

void ConfigurePlaybackRuntimeServiceStateQueries(
    ::Stereo2Spatial::ShellPlaybackRuntimeServices& services,
    std::function<::Stereo2Spatial::BrokeredNativePlaybackService*()> const& nativePlaybackService,
    std::function<::Stereo2Spatial::WindowsMediaPlaybackService*()> const& managedPlaybackService);
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellPlaybackRuntimeServices ShellView::BuildPlaybackRuntimeServices()
{
    auto const nativePlaybackService =
        [this]()
    {
        return m_playbackDomainState.playbackService.get();
    };
    auto const managedPlaybackService =
        [this]()
    {
        return m_playbackDomainState.managedPlaybackService.get();
    };
    ::Stereo2Spatial::ShellPlaybackRuntimeServices services{
        .playNative =
            [this](
                ::Stereo2Spatial::NativePlaybackRequest const& request,
                ::Stereo2Spatial::NativePlaybackProgressCallback const& progressCallback,
                ::Stereo2Spatial::NativePlaybackCompletionCallback const& completionCallback)
        {
            PlaybackService().Play(
                request,
                progressCallback,
                completionCallback);
        },
        .playManaged =
            [this](
                ::Stereo2Spatial::NativePlaybackRequest const& request,
                ::Stereo2Spatial::NativePlaybackProgressCallback const& progressCallback,
                ::Stereo2Spatial::NativePlaybackCompletionCallback const& completionCallback)
        {
            ManagedPlaybackService().Play(
                request,
                progressCallback,
                completionCallback);
        },
    };

    ConfigurePlaybackRuntimeServiceControls(
        services,
        nativePlaybackService,
        managedPlaybackService);
    ConfigurePlaybackRuntimeServiceStateQueries(
        services,
        nativePlaybackService,
        managedPlaybackService);
    return services;
}
} // namespace winrt::Stereo2Spatial::implementation
