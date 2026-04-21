#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "Runtime/NativePlaybackService.h"

namespace Stereo2Spatial
{
enum class ShellPlaybackDriver
{
    None,
    Native,
    WindowsMedia,
};

enum class ShellLibraryPlaybackMode
{
    Source,
    Spatial,
    Binaural,
    Comparison,
};

struct ShellPlaybackTrack
{
    int64_t trackId = 0;
    std::wstring title;
    std::filesystem::path sourcePath;
    std::filesystem::path spatialPath;
    std::filesystem::path binauralPath;
    bool canPlaySource = false;
    bool canPlaySpatial = false;
    bool canPlayBinaural = false;
    bool canPlayComparison = false;
};

struct ShellPlaybackStartDecision
{
    bool accepted = false;
    std::wstring failureSummary;
    std::wstring actionSummary;
    ShellPlaybackDriver driver = ShellPlaybackDriver::None;
    NativePlaybackRequest request;
};

struct ShellPlaybackState
{
    ShellPlaybackDriver activeDriver = ShellPlaybackDriver::None;
    int64_t nowPlayingTrackId = 0;
    std::wstring statusSummary{L"Select a track to start playback."};
    std::wstring backendSummary;
    std::wstring comparisonRouteId{L"source_left_binaural_right"};
    std::wstring transportState{L"idle"};
    std::wstring nowPlayingTitle;
    std::wstring nowPlayingKind;
    double positionSeconds = 0.0;
    double durationSeconds = 0.0;
    double pendingSeekSeconds = 0.0;
    double volumePercent = 100.0;
    double comparisonLeftVolumePercent = 100.0;
    double comparisonRightVolumePercent = 100.0;
    bool busy = false;
    bool comparisonActive = false;
    bool canPause = false;
    bool canResume = false;
    bool canSeek = false;
    bool seekPending = false;

    [[nodiscard]] bool CanPause() const noexcept
    {
        return canPause;
    }

    [[nodiscard]] bool CanResume() const noexcept
    {
        return canResume;
    }

    [[nodiscard]] bool CanSeek() const noexcept
    {
        return canSeek && durationSeconds > 0.0;
    }

    [[nodiscard]] bool CanStop() const noexcept
    {
        return busy;
    }

    [[nodiscard]] bool CanSwapComparisonRoute() const noexcept
    {
        return busy && comparisonActive && nowPlayingKind == L"comparison";
    }

    [[nodiscard]] bool IsComparisonControlsVisible() const noexcept
    {
        return busy && comparisonActive && nowPlayingKind == L"comparison";
    }

    [[nodiscard]] double SeekPositionSeconds() const noexcept
    {
        return seekPending ? pendingSeekSeconds : positionSeconds;
    }

    [[nodiscard]] double SeekMaximumSeconds() const noexcept
    {
        return std::max(durationSeconds, 1.0);
    }
};

class ShellPlaybackCoordinator
{
  public:
    [[nodiscard]] ShellPlaybackState const& State() const noexcept;

    void RestorePersistedVolumes(
        double playbackVolumePercent,
        double comparisonLeftVolumePercent,
        double comparisonRightVolumePercent) noexcept;

    void SetStatusSummary(std::wstring_view summary);
    [[nodiscard]] bool SetPlaybackVolumePercent(double value) noexcept;
    [[nodiscard]] bool SetComparisonLeftVolumePercent(double value) noexcept;
    [[nodiscard]] bool SetComparisonRightVolumePercent(double value) noexcept;

    [[nodiscard]] bool QueueSeek(double requestedSeconds) noexcept;
    [[nodiscard]] std::optional<double> BeginPendingSeek() noexcept;
    void ApplyImmediateSeekPosition(double requestedSeconds) noexcept;

    void SetStopping() noexcept;
    void ApplySimulatedPause() noexcept;
    void ApplySimulatedResume() noexcept;
    [[nodiscard]] NativePlaybackResult BuildSimulatedStopResult() const;

    [[nodiscard]] bool SwapComparisonRoute() noexcept;
    [[nodiscard]] ShellPlaybackStartDecision BeginTrackPlayback(
        ShellPlaybackTrack const& track,
        ShellLibraryPlaybackMode mode,
        bool simulatePlayback);

    void ApplyProgress(NativePlaybackProgress const& progress) noexcept;
    void ApplyCompletion(NativePlaybackResult const& result) noexcept;

    [[nodiscard]] std::wstring PlaybackSessionSummary(std::wstring_view selectedTrackTitle) const;
    [[nodiscard]] std::wstring PlaybackRouteSummary(bool comparisonAvailable) const;
    [[nodiscard]] std::wstring PlaybackTransportSummary() const;

    [[nodiscard]] static std::wstring NormalizeComparisonRouteId(std::wstring_view routeId);
    [[nodiscard]] static std::wstring SwapComparisonRouteId(std::wstring_view routeId);
    [[nodiscard]] static std::wstring PlaybackComparisonRouteSummary(std::wstring_view routeId);
    [[nodiscard]] static std::wstring PlaybackKindSummary(std::wstring_view playbackKind);
    [[nodiscard]] static std::wstring PlaybackProgressSummary(NativePlaybackProgress const& progress);
    [[nodiscard]] static std::wstring FormatPlaybackVolumeSummary(double percent);
    [[nodiscard]] static ShellLibraryPlaybackMode ResolveContinuationMode(
        std::wstring_view playbackKind,
        bool canPlaySpatial,
        bool canPlayBinaural,
        bool canPlayComparison) noexcept;

  private:
    ShellPlaybackState m_state;
};
} // namespace Stereo2Spatial
