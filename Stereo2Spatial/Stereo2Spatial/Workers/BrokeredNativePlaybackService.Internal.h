#pragma once

#include "BrokeredNativePlaybackService.h"
#include "GenerationWorkerProtocol.h"

#include <Windows.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>

#include <nlohmann/json.hpp>

#include <winrt/base.h>

namespace Stereo2Spatial::PlaybackBrokerDetail
{
inline constexpr wchar_t kPlaybackWorkerFlag[] = L"--playback-worker";
#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION) || defined(STEREO2SPATIAL_UNIT_TESTS)
inline constexpr wchar_t kPlaybackWorkerExecutableOverrideEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_EXE";
#endif
inline constexpr auto kPlaybackWorkerCommandTimeout = std::chrono::seconds(5);
inline constexpr auto kPlaybackWorkerHandshakeTimeout = std::chrono::seconds(5);
inline constexpr auto kPlaybackWorkerShutdownTimeout = std::chrono::seconds(5);
inline constexpr auto kPlaybackWorkerAbortWaitTimeout = std::chrono::seconds(2);

std::wstring QuoteCommandLineArgument(std::wstring_view argument);
std::wstring BuildPlaybackWorkerCommandLine(std::wstring_view executablePath);
std::wstring CurrentExecutablePath();
std::wstring ReadEnvironmentVariable(std::wstring_view name);
std::wstring ResolvePlaybackWorkerExecutablePath();
std::wstring NarrowToWideLossy(std::string_view value);
std::optional<std::string> JsonStringValue(
    nlohmann::json const& message,
    char const* key);
std::optional<uint64_t> JsonUInt64Value(
    nlohmann::json const& message,
    char const* key);
} // namespace Stereo2Spatial::PlaybackBrokerDetail

namespace Stereo2Spatial
{
_Moves_lock_(return, source) inline std::unique_lock<std::mutex> MoveHeldLock(
    std::unique_lock<std::mutex>& source) noexcept
{
    return std::move(source);
}

struct BrokeredNativePlaybackService::Impl
{
    struct DetachedWorkerTransport
    {
        HANDLE stdinWrite = nullptr;
        HANDLE stdoutRead = nullptr;
        HANDLE process = nullptr;
        std::thread readerThread;

        [[nodiscard]] bool HasDetachedResources() const noexcept
        {
            return stdinWrite != nullptr ||
                   stdoutRead != nullptr ||
                   process != nullptr ||
                   readerThread.joinable();
        }
    };

    struct EnsureWorkerRunningResult
    {
        bool running = false;
        DetachedWorkerTransport transport;
    };

    struct PendingResponse
    {
        bool ready = false;
        nlohmann::json message;
    };

    struct SessionCallbacks
    {
        NativePlaybackProgressCallback progressCallback;
        NativePlaybackCompletionCallback completionCallback;
    };

    ~Impl();

    void Play(
        NativePlaybackRequest const& request,
        NativePlaybackProgressCallback const& progressCallback,
        NativePlaybackCompletionCallback const& completionCallback);
    void Stop();
    void Pause();
    void Resume();
    void SeekToSeconds(double positionSeconds);
    void SwapComparisonSides();
    void SetVolume(double volume);
    void SetComparisonChannelVolumes(double leftVolume, double rightVolume);
    double Volume() const;
    bool IsPlaying() const;
    bool IsPaused() const;
    bool IsComparisonPlaybackActive() const;
    void Shutdown();

  private:
    [[nodiscard]] EnsureWorkerRunningResult EnsureWorkerRunningLocked(
        std::unique_lock<std::mutex>& lock,
        bool launchIfNeeded);
    void LaunchWorkerLocked(std::unique_lock<std::mutex>& lock);
    Stereo2Spatial::GenerationWorkerReadOptions BuildReadOptionsLocked(
        std::chrono::milliseconds idleTimeout,
        char const* timeoutMessage) const;
    void TerminateWorkerProcessLocked() noexcept;
    [[nodiscard]] DetachedWorkerTransport AbortWorkerLocked(
        std::wstring_view diagnosticEvent,
        std::wstring_view summary,
        std::wstring_view detail) noexcept;
    nlohmann::json SendCommandAndWaitLocked(
        std::unique_lock<std::mutex>& lock,
        nlohmann::json message,
        char const* failureMessage);
    nlohmann::json ReadMessageLocked(
        std::unique_lock<std::mutex>& lock,
        std::chrono::milliseconds idleTimeout,
        char const* timeoutMessage);
    void ReaderLoop();
    void DispatchWorkerMessage(nlohmann::json const& message);
    void UpdateStateFromProgressLocked(NativePlaybackProgress const& progress);
    void HandleWorkerDisconnect(std::wstring_view errorMessage);
    [[nodiscard]] DetachedWorkerTransport CloseWorkerTransportLocked();
    static void CloseDetachedWorkerTransport(DetachedWorkerTransport& transport) noexcept;

    mutable std::mutex mutex;
    std::condition_variable responseCv;
    std::thread readerThread;
    HANDLE stdinWrite = nullptr;
    HANDLE stdoutRead = nullptr;
    HANDLE process = nullptr;
    bool shutdownRequested = false;
    bool workerDisconnected = false;
    uint64_t nextRequestId = 1;
    std::unordered_map<uint64_t, PendingResponse> pendingResponses;
    std::unordered_map<uint64_t, SessionCallbacks> sessionCallbacks;
    uint64_t activeSessionId = 0;
    bool isPlaying = false;
    bool isPaused = false;
    bool isComparisonPlayback = false;
    double outputVolume = 1.0;
    double comparisonLeftVolume = 1.0;
    double comparisonRightVolume = 1.0;
};
} // namespace Stereo2Spatial
