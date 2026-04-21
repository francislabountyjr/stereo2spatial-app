#pragma once

#include "Shell/Playback/PlaybackSessionCommands.h"

#include <functional>

namespace Stereo2Spatial
{
struct ShellPlaybackSeekTimerContext
{
    std::function<bool()> stopTimer;
    std::function<bool()> restartTimer;
    std::function<ShellPlaybackSessionCommandContext()> buildPlaybackSessionCommandContext;
};

void ExecuteStopPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context);
void ExecuteRestartPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context);
void ExecuteSubmitPendingPlaybackSeekTimerInteraction(
    ShellPlaybackSeekTimerContext const& context);
} // namespace Stereo2Spatial
