#pragma once

#include "Shell/Playback/PlaybackCoordinator.h"
#include "Shell/Playback/PlaybackWorkflow.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <optional>
#include <string_view>

#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
struct ShellPlaybackSessionCommandContext
{
    ShellPlaybackCoordinator* playbackCoordinator = nullptr;
    ShellPlaybackWorkflow* playbackWorkflow = nullptr;
    bool simulatePlayback = false;
    std::function<ShellPlaybackRuntime()> playbackRuntime;
    ShellPlaybackUiDispatcher uiDispatcher;
    std::function<std::optional<ShellPlaybackTrack>(int64_t trackId)> resolvePlaybackTrack;
    std::function<int64_t()> selectedTrackId;
    std::function<std::optional<size_t>(int64_t trackId)> projectedTrackIndex;
    std::function<std::optional<int64_t>(size_t index)> projectedTrackIdAt;
    std::function<size_t()> loadedProjectedTrackCount;
    std::function<size_t()> totalProjectedTrackCount;
    std::function<void(int64_t trackId)> synchronizeSelectedTrack;
    std::function<void(int direction, int64_t expectedTrackId, uint32_t desiredCount)> continueAdjacentTrackPlaybackAsync;
    std::function<winrt::Windows::Foundation::IAsyncAction(uint32_t desiredCount)> ensureLibraryTracksLoadedAsync;
    std::function<void(uint32_t desiredCount)> ensureVisibleTrackCount;
    std::function<void()> stopPlaybackSeekTimer;
    std::function<void()> restartPlaybackSeekTimer;
    std::function<void()> raisePlaybackPropertyChanges;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(double volume)> applyPlaybackVolume;
    std::function<void(double leftVolume, double rightVolume)> applyComparisonChannelVolumes;
    std::function<void(double volumePercent)> persistPlaybackVolumePercent;
    std::function<void(double volumePercent)> persistComparisonLeftVolumePercent;
    std::function<void(double volumePercent)> persistComparisonRightVolumePercent;
    std::function<void(NativePlaybackProgress const& progress)> onPlaybackProgress;
    std::function<void(NativePlaybackResult const& result)> onPlaybackCompletion;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

void ExecuteSwapPlaybackComparisonRouteCommand(
    ShellPlaybackSessionCommandContext const& context);
void ExecutePausePlaybackCommand(
    ShellPlaybackSessionCommandContext const& context);
void ExecuteResumePlaybackCommand(
    ShellPlaybackSessionCommandContext const& context);
void ExecuteStopPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context);
void ExecuteSetPlaybackVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double value,
    bool persistValue);
void ExecuteSetComparisonLeftVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double value,
    bool persistValue);
void ExecuteSetComparisonRightVolumePercentCommand(
    ShellPlaybackSessionCommandContext const& context,
    double value,
    bool persistValue);
void ExecuteStartSelectedTrackPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context,
    ShellLibraryPlaybackMode mode);
void ExecuteStartPlaybackForTrackIdCommand(
    ShellPlaybackSessionCommandContext const& context,
    int64_t trackId,
    ShellLibraryPlaybackMode mode,
    bool syncSelection);
void ExecuteStartAdjacentTrackPlaybackCommand(
    ShellPlaybackSessionCommandContext const& context,
    int direction);
winrt::Windows::Foundation::IAsyncAction ExecuteContinueAdjacentTrackPlaybackCommandAsync(
    ShellPlaybackSessionCommandContext context,
    int direction,
    int64_t expectedTrackId,
    uint32_t desiredCount);
void ExecuteQueuePlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context,
    double requestedSeconds);
void ExecuteApplyImmediatePlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context,
    double requestedSeconds);
void ExecuteSubmitPendingPlaybackSeekCommand(
    ShellPlaybackSessionCommandContext const& context);
void ExecuteApplyPlaybackProgressCommand(
    ShellPlaybackSessionCommandContext const& context,
    NativePlaybackProgress const& progress);
void ExecuteApplyPlaybackCompletionCommand(
    ShellPlaybackSessionCommandContext const& context,
    NativePlaybackResult const& result);
} // namespace Stereo2Spatial
