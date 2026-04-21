#pragma once

#include "Shell/Playback/PlaybackSessionCommands.h"

#include <cstdint>
#include <functional>

namespace Stereo2Spatial
{
struct ShellPlaybackInteractionContext
{
    std::function<ShellPlaybackSessionCommandContext()> buildPlaybackSessionCommandContext;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
};

void ExecuteStartSelectedPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    ShellLibraryPlaybackMode mode);
void ExecuteStartTrackPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    int64_t trackId,
    ShellLibraryPlaybackMode mode);
void ExecuteSwapPlaybackComparisonRouteInteraction(
    ShellPlaybackInteractionContext const& context);
void ExecuteAdjacentTrackPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    int direction);
void ExecutePausePlaybackInteraction(
    ShellPlaybackInteractionContext const& context);
void ExecuteResumePlaybackInteraction(
    ShellPlaybackInteractionContext const& context);
void ExecuteStopPlaybackInteraction(
    ShellPlaybackInteractionContext const& context);
void ExecutePlaybackSeekInteraction(
    ShellPlaybackInteractionContext const& context,
    double requestedSeconds);
void ExecutePlaybackVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double value);
void ExecuteComparisonLeftVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double value);
void ExecuteComparisonRightVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double value);
} // namespace Stereo2Spatial
