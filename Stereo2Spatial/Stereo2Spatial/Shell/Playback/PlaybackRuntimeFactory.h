#pragma once

#include "Shell/Playback/PlaybackWorkflow.h"

namespace Stereo2Spatial
{
struct ShellPlaybackRuntimeServices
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

ShellPlaybackRuntime BuildShellPlaybackRuntime(
    std::wstring_view stateRootPath,
    ShellPlaybackRuntimeServices const& services);
} // namespace Stereo2Spatial
