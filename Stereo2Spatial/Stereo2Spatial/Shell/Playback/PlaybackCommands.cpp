#include "pch.h"

#include "Shell/Playback/PlaybackCommands.h"

#include "Shell/Playback/PlaybackInteractionHandlers.h"

namespace Stereo2Spatial
{
void ShellPlaybackCommandAdapter::AttachPlaybackInteractionContextFactory(
    std::function<ShellPlaybackInteractionContext()> factory)
{
    m_buildPlaybackInteractionContext = std::move(factory);
}

void ShellPlaybackCommandAdapter::PlayPreviousTrack() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteAdjacentTrackPlaybackInteraction(context, -1);
}

void ShellPlaybackCommandAdapter::PausePlayback() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecutePausePlaybackInteraction(context);
}

void ShellPlaybackCommandAdapter::ResumePlayback() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteResumePlaybackInteraction(context);
}

void ShellPlaybackCommandAdapter::StopPlayback() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteStopPlaybackInteraction(context);
}

void ShellPlaybackCommandAdapter::PlayNextTrack() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteAdjacentTrackPlaybackInteraction(context, 1);
}

void ShellPlaybackCommandAdapter::SwapPlaybackComparisonRoute() const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteSwapPlaybackComparisonRouteInteraction(context);
}

void ShellPlaybackCommandAdapter::SeekPlayback(double const positionSeconds) const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecutePlaybackSeekInteraction(context, positionSeconds);
}

void ShellPlaybackCommandAdapter::SetComparisonLeftVolume(double const volumePercent) const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteComparisonLeftVolumeInteraction(context, volumePercent);
}

void ShellPlaybackCommandAdapter::SetComparisonRightVolume(double const volumePercent) const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteComparisonRightVolumeInteraction(context, volumePercent);
}

void ShellPlaybackCommandAdapter::SetPlaybackVolume(double const volumePercent) const
{
    ShellPlaybackInteractionContext context{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecutePlaybackVolumeInteraction(context, volumePercent);
}

bool ShellPlaybackCommandAdapter::TryBuildPlaybackInteractionContext(
    ShellPlaybackInteractionContext& context) const
{
    if (!m_buildPlaybackInteractionContext)
    {
        return false;
    }

    context = m_buildPlaybackInteractionContext();
    return static_cast<bool>(context.buildPlaybackSessionCommandContext) &&
           static_cast<bool>(context.updateActionSummary);
}
} // namespace Stereo2Spatial
