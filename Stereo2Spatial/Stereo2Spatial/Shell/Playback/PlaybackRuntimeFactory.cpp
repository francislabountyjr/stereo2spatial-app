#include "pch.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

#include "Diagnostics/DiagnosticsService.h"
#include "App/Recovery/InterruptedWorkloadRecovery.h"

#include <exception>
#include <filesystem>
#include <string>

namespace
{
std::filesystem::path ActivePlaybackPath(
    Stereo2Spatial::NativePlaybackRequest const& request)
{
    if (!request.audioPath.empty())
    {
        return request.audioPath;
    }

    if (!request.comparisonBinauralAudioPath.empty())
    {
        return request.comparisonBinauralAudioPath;
    }

    return request.comparisonSourceAudioPath;
}
} // namespace

namespace Stereo2Spatial
{
ShellPlaybackRuntime BuildShellPlaybackRuntime(
    std::wstring_view const stateRootPath,
    ShellPlaybackRuntimeServices const& services)
{
    auto const stateRoot = std::wstring(stateRootPath);

    ShellPlaybackRuntime runtime;
    runtime.playNative = services.playNative;
    runtime.playManaged = services.playManaged;
    runtime.pauseNative = services.pauseNative;
    runtime.pauseManaged = services.pauseManaged;
    runtime.resumeNative = services.resumeNative;
    runtime.resumeManaged = services.resumeManaged;
    runtime.stopNative = services.stopNative;
    runtime.stopManaged = services.stopManaged;
    runtime.seekNative = services.seekNative;
    runtime.seekManaged = services.seekManaged;
    runtime.nativePlaying = services.nativePlaying;
    runtime.nativePaused = services.nativePaused;
    runtime.managedPlaying = services.managedPlaying;
    runtime.managedPaused = services.managedPaused;
    runtime.nativeComparisonPlaybackActive = services.nativeComparisonPlaybackActive;
    runtime.swapNativeComparisonSides = services.swapNativeComparisonSides;
    runtime.recordActivePlayback =
        [stateRoot](ShellPlaybackDriver const driver, NativePlaybackRequest const& request)
    {
        try
        {
            auto const activePath = ActivePlaybackPath(request);
            RecordActiveWorkloadBreadcrumb(
                stateRoot,
                {
                    .workloadId = L"playback",
                    .kind = L"playback",
                    .driver = driver == ShellPlaybackDriver::Native
                                  ? L"native"
                                  : L"windows_media",
                    .title = activePath.filename().native(),
                    .path = activePath.native(),
                });
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"workload.breadcrumb_record",
                L"Recording an active playback breadcrumb failed.",
                error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"workload.breadcrumb_record",
                L"Recording an active playback breadcrumb failed.");
        }
    };
    runtime.clearActivePlayback =
        [stateRoot](ShellPlaybackDriver)
    {
        ClearActiveWorkloadBreadcrumb(
            stateRoot,
            L"playback");
    };
    return runtime;
}
} // namespace Stereo2Spatial
