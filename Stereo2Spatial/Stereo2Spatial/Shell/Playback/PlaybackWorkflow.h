#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

#include "Runtime/NativePlaybackService.h"
#include "Shell/Playback/PlaybackCoordinator.h"

namespace Stereo2Spatial
{
using ShellPlaybackUiDispatcher =
    std::function<void(std::function<void()>)>;
using ShellPlaybackProgressSink =
    std::function<void(NativePlaybackProgress const&)>;
using ShellPlaybackCompletionSink =
    std::function<void(NativePlaybackResult const&)>;

struct ShellPlaybackRuntime
{
    std::function<void(
        NativePlaybackRequest const&,
        NativePlaybackProgressCallback const&,
        NativePlaybackCompletionCallback const&)>
        playNative;
    std::function<void(
        NativePlaybackRequest const&,
        NativePlaybackProgressCallback const&,
        NativePlaybackCompletionCallback const&)>
        playManaged;
    std::function<void(
        ShellPlaybackDriver,
        NativePlaybackRequest const&)>
        recordActivePlayback;
    std::function<void(ShellPlaybackDriver)> clearActivePlayback;
    std::function<void()> pauseNative;
    std::function<void()> pauseManaged;
    std::function<void()> resumeNative;
    std::function<void()> resumeManaged;
    std::function<void()> stopNative;
    std::function<void()> stopManaged;
    std::function<void(double)> seekNative;
    std::function<void(double)> seekManaged;
    std::function<bool()> nativePlaying;
    std::function<bool()> nativePaused;
    std::function<bool()> managedPlaying;
    std::function<bool()> managedPaused;
    std::function<bool()> nativeComparisonPlaybackActive;
    std::function<void()> swapNativeComparisonSides;
};

class ShellPlaybackWorkflow
{
  public:
    void StartPlayback(
        ShellPlaybackStartDecision const& decision,
        bool simulatePlayback,
        ShellPlaybackRuntime const& runtime,
        ShellPlaybackUiDispatcher const& dispatcher,
        ShellPlaybackProgressSink const& progressSink,
        ShellPlaybackCompletionSink const& completionSink);
    void PausePlayback(
        ShellPlaybackDriver activeDriver,
        ShellPlaybackRuntime const& runtime) const;
    void ResumePlayback(
        ShellPlaybackDriver activeDriver,
        ShellPlaybackRuntime const& runtime) const;
    void StopPlayback(
        ShellPlaybackDriver activeDriver,
        ShellPlaybackRuntime const& runtime) const;
    void SeekPlayback(
        ShellPlaybackDriver activeDriver,
        ShellPlaybackRuntime const& runtime,
        double positionSeconds) const;
    [[nodiscard]] bool SwapActiveComparisonSides(
        bool comparisonActive,
        ShellPlaybackRuntime const& runtime) const;

  private:
    void StopInactivePlaybackServicesForReplacement(
        ShellPlaybackDriver activeDriver,
        ShellPlaybackRuntime const& runtime) const;

    std::shared_ptr<std::atomic<std::uint64_t>> m_activeGeneration{
        std::make_shared<std::atomic<std::uint64_t>>(0)};
};
} // namespace Stereo2Spatial
