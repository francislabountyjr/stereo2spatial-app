#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackInteractionHandlers.h"
#include "Shell/Playback/PlaybackPresentation.h"
#include "Shell/Playback/PlaybackSessionCommands.h"
#include "Shell/Playback/SystemMedia/ShellSystemMediaTransportBridge.h"

#include <utility>

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSystemMediaTransportBridgeContext ShellView::BuildSystemMediaTransportBridgeContext()
{
    auto const dispatcher = DispatcherQueue();
    auto const weak = get_weak();
    return ::Stereo2Spatial::ShellSystemMediaTransportBridgeContext{
        .windowHandle = reinterpret_cast<HWND>(m_lifecycleState.windowHandle),
        .buildUpdateRequest =
            [this]()
        {
            return ::Stereo2Spatial::BuildPlaybackSystemMediaUpdateRequest(
                BuildPlaybackPresentationContext());
        },
        .uiDispatcher =
            [dispatcher, weak](std::function<void()> work)
        {
            dispatcher.TryEnqueue([weak, work = std::move(work)]() mutable
                                  {
                        if (weak.get() && work)
                        {
                            work();
                        } });
        },
        .handlePauseCommand =
            [this]()
        {
            ::Stereo2Spatial::ExecutePausePlaybackInteraction(
                BuildPlaybackInteractionContext());
        },
        .handlePlayCommand =
            [this]()
        {
            if (m_playbackDomainState.playbackCoordinator.State().CanResume())
            {
                ::Stereo2Spatial::ExecuteResumePlaybackInteraction(
                    BuildPlaybackInteractionContext());
                return;
            }

            if (m_catalogDomainState.selectedLibraryTrackId == 0)
            {
                return;
            }

            auto const playbackPresentation = BuildPlaybackPresentationContext();
            auto const mode =
                ::Stereo2Spatial::ShellPlaybackCoordinator::ResolveContinuationMode(
                    m_playbackDomainState.playbackCoordinator.State().nowPlayingKind,
                    ::Stereo2Spatial::CanPlaySelectedPlaybackSpatial(playbackPresentation),
                    ::Stereo2Spatial::CanPlaySelectedPlaybackBinaural(playbackPresentation),
                    ::Stereo2Spatial::CanPlaySelectedPlaybackComparison(playbackPresentation));
            ::Stereo2Spatial::ExecuteStartSelectedPlaybackInteraction(
                BuildPlaybackInteractionContext(),
                mode);
        },
        .handleStopCommand =
            [this]()
        {
            ::Stereo2Spatial::ExecuteStopPlaybackInteraction(
                BuildPlaybackInteractionContext());
        },
        .handleAdjacentTrackCommand =
            [this](int const direction)
        {
            ::Stereo2Spatial::ExecuteAdjacentTrackPlaybackInteraction(
                BuildPlaybackInteractionContext(),
                direction);
        },
        .handleSeekCommand =
            [this](double const requestedSeconds)
        {
            ::Stereo2Spatial::ExecuteApplyImmediatePlaybackSeekCommand(
                BuildPlaybackSessionCommandContext(),
                requestedSeconds);
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
