#include "pch.h"
#include "Shell/Playback/PlaybackSeekTimerHandlers.h"

namespace Stereo2Spatial
{
void ExecuteStopPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context)
{
    if (context.stopTimer)
    {
        (void)context.stopTimer();
    }
}

void ExecuteRestartPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context)
{
    if (context.restartTimer)
    {
        (void)context.restartTimer();
    }
}

void ExecuteSubmitPendingPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context)
{
    if (!context.buildPlaybackSessionCommandContext)
    {
        return;
    }

    ExecuteSubmitPendingPlaybackSeekCommand(
        context.buildPlaybackSessionCommandContext());
}
} // namespace Stereo2Spatial
