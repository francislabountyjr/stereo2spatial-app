#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace Stereo2Spatial
{
struct NativePlaybackRequest
{
    std::filesystem::path audioPath;
    std::filesystem::path comparisonSourceAudioPath;
    std::filesystem::path comparisonBinauralAudioPath;
    std::string comparisonRouteId = "source_left_binaural_right";
    std::string preferredBackend = "auto";
    uint32_t targetSampleRate = 0;
    int64_t startFrame = 0;
};

struct NativePlaybackProgress
{
    std::string headline;
    std::string detail;
    std::string phase;
    std::string severity = "info";
    std::string transportState;
    std::string backend;
    std::string layout;
    std::string sessionKind = "artifact";
    std::string comparisonRouteId;
    uint32_t sampleRate = 0;
    int64_t positionFrames = 0;
    int64_t durationFrames = 0;
    double positionSeconds = 0.0;
    double durationSeconds = 0.0;
    bool canPause = false;
    bool canResume = false;
    bool canSeek = false;
    bool canStop = false;
};

struct NativePlaybackResult
{
    std::filesystem::path canonicalAudioPath;
    std::string backend;
    std::string layout;
    std::string sessionKind = "artifact";
    std::string comparisonRouteId;
    bool usedBackendFallback = false;
    bool stopped = false;
    int64_t sampleRate = 0;
    int64_t channelCount = 0;
    int64_t frameCount = 0;
    int64_t playbackPositionFrames = 0;
    double durationSeconds = 0.0;
    double playbackPositionSeconds = 0.0;
    std::vector<std::string> warnings;
};

using NativePlaybackProgressCallback =
    std::function<void(NativePlaybackProgress const&)>;
using NativePlaybackCompletionCallback =
    std::function<void(NativePlaybackResult const&)>;
using NativePlaybackComparisonRouteProvider =
    std::function<std::string()>;
using NativePlaybackVolumeProvider =
    std::function<double()>;
using NativePlaybackComparisonChannelVolumeProvider =
    std::function<std::pair<double, double>()>;

NativePlaybackResult RunNativePlayback(
    NativePlaybackRequest const& request,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback = {},
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider = {},
    NativePlaybackVolumeProvider const& volumeProvider = {},
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider = {});

class NativePlaybackService
{
  public:
    NativePlaybackService();
    ~NativePlaybackService();

    NativePlaybackService(NativePlaybackService const&) = delete;
    NativePlaybackService& operator=(NativePlaybackService const&) = delete;

    void Play(
        NativePlaybackRequest const& request,
        NativePlaybackProgressCallback const& progressCallback = {},
        NativePlaybackCompletionCallback const& completionCallback = {});
    void Stop();
    void Pause();
    void Resume();
    void SeekToSeconds(double positionSeconds);
    void SetComparisonRoute(std::string routeId);
    void SwapComparisonSides();
    void SetVolume(double volume);
    void SetComparisonChannelVolumes(double leftVolume, double rightVolume);
    double Volume() const;
    bool IsPlaying() const;
    bool IsPaused() const;
    bool IsComparisonPlaybackActive() const;

  private:
    enum class InterruptAction
    {
        None,
        Stop,
        Pause,
        Replace,
    };

    struct PendingPlayback
    {
        NativePlaybackRequest request;
        NativePlaybackProgressCallback progressCallback;
        NativePlaybackCompletionCallback completionCallback;
    };

    void WorkerMain();

    mutable std::mutex m_mutex;
    std::condition_variable m_conditionVariable;
    std::thread m_workerThread;
    std::shared_ptr<std::atomic_bool> m_activeStopRequested;
    std::unique_ptr<PendingPlayback> m_pendingPlayback;
    std::unique_ptr<PendingPlayback> m_pausedPlayback;
    NativePlaybackRequest m_activeRequest;
    NativePlaybackProgressCallback m_activeProgressCallback;
    NativePlaybackCompletionCallback m_activeCompletionCallback;
    std::string m_activeComparisonRouteId = "source_left_binaural_right";
    std::string m_activeBackend;
    std::string m_activeLayout;
    std::string m_activeSessionKind = "artifact";
    int64_t m_activePositionFrames = 0;
    int64_t m_activeDurationFrames = 0;
    uint32_t m_activeSampleRate = 0;
    InterruptAction m_interruptAction = InterruptAction::None;
    bool m_isPlaying = false;
    bool m_isPaused = false;
    bool m_isComparisonPlayback = false;
    bool m_shutdownRequested = false;
    std::atomic<double> m_outputVolume{1.0};
    std::atomic<double> m_comparisonLeftVolume{1.0};
    std::atomic<double> m_comparisonRightVolume{1.0};
};
} // namespace Stereo2Spatial
