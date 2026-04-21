#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackInteractionHandlers.h"
#include "Shell/Playback/PlaybackSeekTimerHandlers.h"
#include "Shell/Playback/PlaybackSessionCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellPlaybackInteractionContext ShellView::BuildPlaybackInteractionContext()
{
    return ::Stereo2Spatial::ShellPlaybackInteractionContext{
        .buildPlaybackSessionCommandContext =
            [this]()
        {
            return BuildPlaybackSessionCommandContext();
        },
        .updateActionSummary =
            [this](hstring const& summary)
        {
            UpdateActionSummary(summary);
        },
    };
}

::Stereo2Spatial::ShellPlaybackSeekTimerContext ShellView::BuildPlaybackSeekTimerContext()
{
    return ::Stereo2Spatial::ShellPlaybackSeekTimerContext{
        .stopTimer =
            [this]()
        {
            if (!m_lifecycleState.playbackSeekTimer)
            {
                return false;
            }

            m_lifecycleState.playbackSeekTimer.Stop();
            return true;
        },
        .restartTimer =
            [this]()
        {
            if (!m_lifecycleState.playbackSeekTimer)
            {
                return false;
            }

            m_lifecycleState.playbackSeekTimer.Stop();
            m_lifecycleState.playbackSeekTimer.Start();
            return true;
        },
        .buildPlaybackSessionCommandContext =
            [this]()
        {
            return BuildPlaybackSessionCommandContext();
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
