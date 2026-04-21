#include "pch.h"
#include "Shell/Playback/PlaybackSessionCommands.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Runtime/NativePlaybackRequestContract.h"

#include <algorithm>
#include <string>

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
using Stereo2Spatial::NativePlaybackProgress;
using Stereo2Spatial::NativePlaybackResult;
using Stereo2Spatial::ShellLibraryPlaybackMode;
using Stereo2Spatial::ShellPlaybackCoordinator;
using Stereo2Spatial::ShellPlaybackRuntime;
using Stereo2Spatial::ShellPlaybackSessionCommandContext;
using Stereo2Spatial::ShellPlaybackTrack;

void RaisePropertyChanged(
    ShellPlaybackSessionCommandContext const& context,
    std::wstring_view const propertyName)
{
    if (context.raisePropertyChanged)
    {
        context.raisePropertyChanged(propertyName);
    }
}

void RaisePlaybackPropertyChanges(
    ShellPlaybackSessionCommandContext const& context)
{
    if (context.raisePlaybackPropertyChanges)
    {
        context.raisePlaybackPropertyChanges();
    }
}

void UpdateActionSummary(
    ShellPlaybackSessionCommandContext const& context,
    std::wstring_view const summary)
{
    if (context.updateActionSummary)
    {
        context.updateActionSummary(hstring{summary});
    }
}

ShellPlaybackRuntime ResolvePlaybackRuntime(
    ShellPlaybackSessionCommandContext const& context)
{
    if (context.playbackRuntime)
    {
        return context.playbackRuntime();
    }

    return {};
}

int64_t ResolveSelectedTrackId(
    ShellPlaybackSessionCommandContext const& context)
{
    return context.selectedTrackId ? context.selectedTrackId() : 0;
}

size_t ResolveLoadedProjectedTrackCount(
    ShellPlaybackSessionCommandContext const& context)
{
    return context.loadedProjectedTrackCount ? context.loadedProjectedTrackCount() : 0;
}

size_t ResolveTotalProjectedTrackCount(
    ShellPlaybackSessionCommandContext const& context)
{
    auto const loadedCount = ResolveLoadedProjectedTrackCount(context);
    auto const totalCount = context.totalProjectedTrackCount ? context.totalProjectedTrackCount() : loadedCount;
    return std::max(loadedCount, totalCount);
}

std::optional<ShellPlaybackTrack> ResolvePlaybackTrack(
    ShellPlaybackSessionCommandContext const& context,
    int64_t const trackId)
{
    if (trackId == 0 || !context.resolvePlaybackTrack)
    {
        return std::nullopt;
    }

    return context.resolvePlaybackTrack(trackId);
}

ShellPlaybackCoordinator* PlaybackCoordinator(
    ShellPlaybackSessionCommandContext const& context)
{
    return context.playbackCoordinator;
}

Stereo2Spatial::ShellPlaybackWorkflow* PlaybackWorkflow(
    ShellPlaybackSessionCommandContext const& context)
{
    return context.playbackWorkflow;
}

void StartPlaybackForResolvedTrack(
    ShellPlaybackSessionCommandContext const& context,
    ShellPlaybackTrack const& track,
    ShellLibraryPlaybackMode const mode,
    bool const syncSelection)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr)
    {
        return;
    }

    if (track.trackId == 0)
    {
        UpdateActionSummary(context, L"Select a library track before starting playback.");
        return;
    }

    if (syncSelection && context.synchronizeSelectedTrack)
    {
        context.synchronizeSelectedTrack(track.trackId);
    }

    auto const decision = coordinator->BeginTrackPlayback(
        track,
        mode,
        context.simulatePlayback);
    if (!decision.accepted)
    {
        UpdateActionSummary(context, decision.failureSummary);
        return;
    }

    if (context.stopPlaybackSeekTimer)
    {
        context.stopPlaybackSeekTimer();
    }

    RaisePlaybackPropertyChanges(context);

    auto const& playbackState = coordinator->State();
    Stereo2Spatial::LogDiagnosticsInfo(
        L"playback.started",
        L"Library playback started.",
        L"track_id=" + std::to_wstring(track.trackId) +
            L"; title=" + playbackState.nowPlayingTitle +
            L"; mode=" + playbackState.nowPlayingKind);
    UpdateActionSummary(context, decision.actionSummary);

    auto dispatcher = context.uiDispatcher;
    if (!dispatcher)
    {
        dispatcher =
            [](std::function<void()> work)
        {
            if (work)
            {
                work();
            }
        };
    }

    auto const progressSink = context.onPlaybackProgress
                                  ? context.onPlaybackProgress
                                  : [](NativePlaybackProgress const&) {};
    auto const completionSink = context.onPlaybackCompletion
                                    ? context.onPlaybackCompletion
                                    : [](NativePlaybackResult const&) {};

    workflow->StartPlayback(
        decision,
        context.simulatePlayback,
        ResolvePlaybackRuntime(context),
        dispatcher,
        progressSink,
        completionSink);

    if (context.simulatePlayback)
    {
        Stereo2Spatial::LogDiagnosticsInfo(
            L"playback.simulated",
            L"Simulated playback session started for packaged UI automation.",
            L"title=" + playbackState.nowPlayingTitle +
                L"; kind=" + playbackState.nowPlayingKind);
    }
}

void StartAdjacentTrackPlaybackCore(
    ShellPlaybackSessionCommandContext const& context,
    int const direction,
    bool const allowAsyncContinuation)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr || direction == 0)
    {
        return;
    }

    auto const playbackState = coordinator->State();
    auto const activeTrackId = (playbackState.busy && playbackState.nowPlayingTrackId != 0)
                                   ? playbackState.nowPlayingTrackId
                                   : ResolveSelectedTrackId(context);
    if (activeTrackId == 0)
    {
        return;
    }

    auto const currentIndex = context.projectedTrackIndex
                                  ? context.projectedTrackIndex(activeTrackId)
                                  : std::optional<size_t>{};
    if (!currentIndex.has_value())
    {
        return;
    }

    auto const nextIndex = static_cast<int64_t>(*currentIndex) + direction;
    auto const totalProjectedTrackCount = ResolveTotalProjectedTrackCount(context);
    if (nextIndex < 0 || nextIndex >= static_cast<int64_t>(totalProjectedTrackCount))
    {
        return;
    }

    auto const loadedProjectedTrackCount = ResolveLoadedProjectedTrackCount(context);
    if (nextIndex >= static_cast<int64_t>(loadedProjectedTrackCount))
    {
        if (allowAsyncContinuation && context.continueAdjacentTrackPlaybackAsync)
        {
            context.continueAdjacentTrackPlaybackAsync(
                direction,
                activeTrackId,
                static_cast<uint32_t>(nextIndex + 1));
        }
        return;
    }

    auto const nextTrackId = context.projectedTrackIdAt
                                 ? context.projectedTrackIdAt(static_cast<size_t>(nextIndex))
                                 : std::optional<int64_t>{};
    if (!nextTrackId.has_value())
    {
        return;
    }

    if (context.ensureVisibleTrackCount)
    {
        context.ensureVisibleTrackCount(static_cast<uint32_t>(nextIndex + 1));
    }

    auto const nextTrack = ResolvePlaybackTrack(context, *nextTrackId);
    if (!nextTrack.has_value())
    {
        return;
    }

    auto const mode = ShellPlaybackCoordinator::ResolveContinuationMode(
        playbackState.nowPlayingKind,
        nextTrack->canPlaySpatial,
        nextTrack->canPlayBinaural,
        nextTrack->canPlayComparison);

    StartPlaybackForResolvedTrack(context, *nextTrack, mode, true);
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteSwapPlaybackComparisonRouteCommand(
    ShellPlaybackSessionCommandContext const& context)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr)
    {
        return;
    }

    if (!coordinator->State().CanSwapComparisonRoute())
    {
        UpdateActionSummary(context, L"Select a track with binaural audio before changing compare mode.");
        return;
    }

    if (!coordinator->SwapComparisonRoute())
    {
        return;
    }

    if (workflow->SwapActiveComparisonSides(
            coordinator->State().comparisonActive,
            ResolvePlaybackRuntime(context)))
    {
        UpdateActionSummary(context, L"Swapped the compare channels.");
    }
    else
    {
        UpdateActionSummary(context, L"Updated compare mode for the selected track.");
    }

    RaisePlaybackPropertyChanges(context);
}

void ExecutePausePlaybackCommand(
    ShellPlaybackSessionCommandContext const& context)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr || !coordinator->State().CanPause())
    {
        return;
    }

    if (context.simulatePlayback)
    {
        coordinator->ApplySimulatedPause();
        RaisePlaybackPropertyChanges(context);
        return;
    }

    auto const activeDriver = coordinator->State().activeDriver;
    coordinator->SetStatusSummary(L"Pausing playback...");
    RaisePlaybackPropertyChanges(context);
    workflow->PausePlayback(activeDriver, ResolvePlaybackRuntime(context));
}

void ExecuteResumePlaybackCommand(
    ShellPlaybackSessionCommandContext const& context)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr || !coordinator->State().CanResume())
    {
        return;
    }

    if (context.simulatePlayback)
    {
        coordinator->ApplySimulatedResume();
        RaisePlaybackPropertyChanges(context);
        return;
    }

    auto const activeDriver = coordinator->State().activeDriver;
    coordinator->SetStatusSummary(L"Resuming playback...");
    RaisePlaybackPropertyChanges(context);
    workflow->ResumePlayback(activeDriver, ResolvePlaybackRuntime(context));
}

void ExecuteStopPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr || !coordinator->State().busy)
    {
        return;
    }

    coordinator->SetStopping();
    if (context.stopPlaybackSeekTimer)
    {
        context.stopPlaybackSeekTimer();
    }

    if (context.simulatePlayback)
    {
        ExecuteApplyPlaybackCompletionCommand(
            context,
            coordinator->BuildSimulatedStopResult());
        return;
    }

    RaisePlaybackPropertyChanges(context);
    workflow->StopPlayback(
        coordinator->State().activeDriver,
        ResolvePlaybackRuntime(context));
}

void ExecuteSetPlaybackVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double const value,
    bool const persistValue)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr || !coordinator->SetPlaybackVolumePercent(value))
    {
        return;
    }

    if (context.applyPlaybackVolume)
    {
        context.applyPlaybackVolume(coordinator->State().volumePercent / 100.0);
    }
    if (persistValue && context.persistPlaybackVolumePercent)
    {
        context.persistPlaybackVolumePercent(coordinator->State().volumePercent);
    }

    RaisePropertyChanged(context, L"PlaybackVolumePercent");
    RaisePropertyChanged(context, L"PlaybackVolumeSummary");
}

void ExecuteSetComparisonLeftVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double const value,
    bool const persistValue)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr || !coordinator->SetComparisonLeftVolumePercent(value))
    {
        return;
    }

    if (context.applyComparisonChannelVolumes)
    {
        context.applyComparisonChannelVolumes(
            coordinator->State().comparisonLeftVolumePercent / 100.0,
            coordinator->State().comparisonRightVolumePercent / 100.0);
    }
    if (persistValue && context.persistComparisonLeftVolumePercent)
    {
        context.persistComparisonLeftVolumePercent(
            coordinator->State().comparisonLeftVolumePercent);
    }

    RaisePropertyChanged(context, L"ComparisonLeftVolumePercent");
    RaisePropertyChanged(context, L"ComparisonLeftVolumeSummary");
}

void ExecuteSetComparisonRightVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double const value,
    bool const persistValue)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr || !coordinator->SetComparisonRightVolumePercent(value))
    {
        return;
    }

    if (context.applyComparisonChannelVolumes)
    {
        context.applyComparisonChannelVolumes(
            coordinator->State().comparisonLeftVolumePercent / 100.0,
            coordinator->State().comparisonRightVolumePercent / 100.0);
    }
    if (persistValue && context.persistComparisonRightVolumePercent)
    {
        context.persistComparisonRightVolumePercent(
            coordinator->State().comparisonRightVolumePercent);
    }

    RaisePropertyChanged(context, L"ComparisonRightVolumePercent");
    RaisePropertyChanged(context, L"ComparisonRightVolumeSummary");
}

void ExecuteStartSelectedTrackPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context,
    ShellLibraryPlaybackMode const mode)
{
    auto const trackId = ResolveSelectedTrackId(context);
    if (trackId == 0)
    {
        UpdateActionSummary(context, L"Select a library track before starting playback.");
        return;
    }

    ExecuteStartPlaybackForTrackIdCommand(context, trackId, mode, false);
}

void ExecuteStartPlaybackForTrackIdCommand(
    ShellPlaybackSessionCommandContext const& context,
    int64_t const trackId,
    ShellLibraryPlaybackMode const mode,
    bool const syncSelection)
{
    if (trackId == 0)
    {
        UpdateActionSummary(context, L"Select a library track before starting playback.");
        return;
    }

    auto const track = ResolvePlaybackTrack(context, trackId);
    if (!track.has_value())
    {
        UpdateActionSummary(context, L"The selected library track is no longer available.");
        return;
    }

    StartPlaybackForResolvedTrack(context, *track, mode, syncSelection);
}

void ExecuteStartAdjacentTrackPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context,
    int const direction)
{
    StartAdjacentTrackPlaybackCore(context, direction, true);
}

IAsyncAction ExecuteContinueAdjacentTrackPlaybackCommandAsync(
    ShellPlaybackSessionCommandContext context,
    int const direction,
    int64_t const expectedTrackId,
    uint32_t const desiredCount)
{
    std::exception_ptr unexpectedError;
    try
    {
        if (context.ensureLibraryTracksLoadedAsync)
        {
            co_await context.ensureLibraryTracksLoadedAsync(desiredCount);
        }

        auto* const coordinator = PlaybackCoordinator(context);
        if (coordinator == nullptr)
        {
            co_return;
        }

        auto const playbackState = coordinator->State();
        auto const activeTrackId = (playbackState.busy && playbackState.nowPlayingTrackId != 0)
                                       ? playbackState.nowPlayingTrackId
                                       : ResolveSelectedTrackId(context);
        if (activeTrackId != expectedTrackId)
        {
            co_return;
        }

        StartAdjacentTrackPlaybackCore(context, direction, false);
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr && context.reportUnexpectedAsyncFailure)
    {
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"playback.continue_adjacent_async",
            L"Continuing adjacent playback failed unexpectedly.",
            L"Couldn't continue playback to the next track.");
    }
}

void ExecuteQueuePlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context,
    double const requestedSeconds)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr || !coordinator->QueueSeek(requestedSeconds))
    {
        return;
    }

    RaisePlaybackPropertyChanges(context);
    if (context.restartPlaybackSeekTimer)
    {
        context.restartPlaybackSeekTimer();
    }
}

void ExecuteApplyImmediatePlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context,
    double const requestedSeconds)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr || !coordinator->State().CanSeek())
    {
        return;
    }

    coordinator->ApplyImmediateSeekPosition(requestedSeconds);
    RaisePlaybackPropertyChanges(context);
    workflow->SeekPlayback(
        coordinator->State().activeDriver,
        ResolvePlaybackRuntime(context),
        requestedSeconds);
}

void ExecuteSubmitPendingPlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context)
{
    auto* const coordinator = PlaybackCoordinator(context);
    auto* const workflow = PlaybackWorkflow(context);
    if (coordinator == nullptr || workflow == nullptr)
    {
        return;
    }

    auto const targetSeconds = coordinator->BeginPendingSeek();
    if (!targetSeconds.has_value())
    {
        return;
    }

    RaisePlaybackPropertyChanges(context);
    workflow->SeekPlayback(
        coordinator->State().activeDriver,
        ResolvePlaybackRuntime(context),
        *targetSeconds);
}

void ExecuteApplyPlaybackProgressCommand(
    ShellPlaybackSessionCommandContext const& context,
    NativePlaybackProgress const& progress)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr)
    {
        return;
    }

    coordinator->ApplyProgress(progress);

    if (IsFailedNativePlaybackProgress(progress))
    {
        Stereo2Spatial::LogDiagnosticsError(
            L"playback.failed",
            L"Playback failed.",
            winrt::to_hstring(progress.detail).c_str());
        UpdateActionSummary(
            context,
            std::wstring(L"Playback failed: ") +
                std::wstring(winrt::to_hstring(progress.detail).c_str()));
    }
    else if (progress.headline == "Playback Stopped")
    {
        UpdateActionSummary(context, L"Stopped the active playback session.");
    }

    RaisePlaybackPropertyChanges(context);
}

void ExecuteApplyPlaybackCompletionCommand(
    ShellPlaybackSessionCommandContext const& context,
    NativePlaybackResult const& result)
{
    auto* const coordinator = PlaybackCoordinator(context);
    if (coordinator == nullptr)
    {
        return;
    }

    auto const completedTitle = coordinator->State().nowPlayingTitle;
    auto const completedKind = coordinator->State().nowPlayingKind;
    coordinator->ApplyCompletion(result);
    if (context.stopPlaybackSeekTimer)
    {
        context.stopPlaybackSeekTimer();
    }

    if (result.stopped)
    {
        UpdateActionSummary(context, L"Playback stopped.");
    }
    else
    {
        Stereo2Spatial::LogDiagnosticsInfo(
            L"playback.completed",
            L"Playback completed.",
            L"title=" + completedTitle +
                L"; kind=" + completedKind);
    }

    RaisePlaybackPropertyChanges(context);
}
} // namespace Stereo2Spatial
