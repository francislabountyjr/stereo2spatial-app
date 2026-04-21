#include "pch.h"
#include "Shell/Playback/PlaybackInteractionHandlers.h"

namespace
{
std::wstring MissingTrackPlaybackSummary(
    ::Stereo2Spatial::ShellLibraryPlaybackMode const mode)
{
    switch (mode)
    {
    case ::Stereo2Spatial::ShellLibraryPlaybackMode::Spatial:
        return L"The selected library track could not be resolved for spatial playback.";
    case ::Stereo2Spatial::ShellLibraryPlaybackMode::Binaural:
        return L"The selected library track could not be resolved for binaural playback.";
    case ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison:
        return L"The selected library track could not be resolved for compare playback.";
    default:
        return L"The selected library track could not be resolved for source playback.";
    }
}

std::optional<::Stereo2Spatial::ShellPlaybackSessionCommandContext> BuildSessionCommandContext(
    ::Stereo2Spatial::ShellPlaybackInteractionContext const& context)
{
    if (!context.buildPlaybackSessionCommandContext)
    {
        return std::nullopt;
    }

    return context.buildPlaybackSessionCommandContext();
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteStartSelectedPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    ShellLibraryPlaybackMode const mode)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteStartSelectedTrackPlaybackCommand(*commandContext, mode);
    }
}

void ExecuteStartTrackPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    int64_t const trackId,
    ShellLibraryPlaybackMode const mode)
{
    if (trackId == 0)
    {
        if (context.updateActionSummary)
        {
            context.updateActionSummary(
                winrt::hstring{MissingTrackPlaybackSummary(mode)});
        }
        return;
    }

    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteStartPlaybackForTrackIdCommand(*commandContext, trackId, mode, true);
    }
}

void ExecuteSwapPlaybackComparisonRouteInteraction(
    ShellPlaybackInteractionContext const& context)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteSwapPlaybackComparisonRouteCommand(*commandContext);
    }
}

void ExecuteAdjacentTrackPlaybackInteraction(
    ShellPlaybackInteractionContext const& context,
    int const direction)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteStartAdjacentTrackPlaybackCommand(*commandContext, direction);
    }
}

void ExecutePausePlaybackInteraction(
    ShellPlaybackInteractionContext const& context)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecutePausePlaybackCommand(*commandContext);
    }
}

void ExecuteResumePlaybackInteraction(
    ShellPlaybackInteractionContext const& context)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteResumePlaybackCommand(*commandContext);
    }
}

void ExecuteStopPlaybackInteraction(
    ShellPlaybackInteractionContext const& context)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteStopPlaybackCommand(*commandContext);
    }
}

void ExecutePlaybackSeekInteraction(
    ShellPlaybackInteractionContext const& context,
    double const requestedSeconds)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteQueuePlaybackSeekCommand(*commandContext, requestedSeconds);
    }
}

void ExecutePlaybackVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double const value)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteSetPlaybackVolumePercentCommand(*commandContext, value, true);
    }
}

void ExecuteComparisonLeftVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double const value)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteSetComparisonLeftVolumePercentCommand(*commandContext, value, true);
    }
}

void ExecuteComparisonRightVolumeInteraction(
    ShellPlaybackInteractionContext const& context,
    double const value)
{
    if (auto const commandContext = BuildSessionCommandContext(context))
    {
        ExecuteSetComparisonRightVolumePercentCommand(*commandContext, value, true);
    }
}
} // namespace Stereo2Spatial
