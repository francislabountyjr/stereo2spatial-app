#include "TestSupport.h"

#include "Runtime/NativePlaybackService.h"
#include "Runtime/NativePlaybackService.Shared.h"

#include <CppUnitTest.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::NativePlaybackDetail
{
NativePlaybackRunner& ActiveNativePlaybackRunner()
{
    static NativePlaybackRunner runner;
    return runner;
}
} // namespace Stereo2Spatial::NativePlaybackDetail

namespace
{
class ScopedNativePlaybackRunner
{
  public:
    explicit ScopedNativePlaybackRunner(Stereo2Spatial::NativePlaybackDetail::NativePlaybackRunner runner)
        : m_previous(Stereo2Spatial::NativePlaybackDetail::ActiveNativePlaybackRunner())
    {
        Stereo2Spatial::NativePlaybackDetail::ActiveNativePlaybackRunner() = std::move(runner);
    }

    ~ScopedNativePlaybackRunner()
    {
        Stereo2Spatial::NativePlaybackDetail::ActiveNativePlaybackRunner() = m_previous;
    }

  private:
    Stereo2Spatial::NativePlaybackDetail::NativePlaybackRunner m_previous;
};

bool WaitForCondition(
    std::chrono::milliseconds const timeout,
    std::function<bool()> const& predicate)
{
    auto const deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline)
    {
        if (predicate())
        {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return predicate();
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(NativePlaybackServiceTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(PauseSeekResumeRestartsPlaybackFromTheRequestedFrame)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(StopWhilePausedCompletesThePausedPlaybackSnapshot)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackFailurePublishesFailureProgressAndClearsActiveState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(PauseSeekResumeRestartsPlaybackFromTheRequestedFrame){
                                                std::mutex stateMutex;
std::condition_variable stateCv;
std::vector<int64_t> startFrames;

ScopedNativePlaybackRunner runner(
    [&](NativePlaybackRequest const& request,
        std::atomic_bool const& stopRequested,
        NativePlaybackProgressCallback const& progressCallback,
        NativePlaybackComparisonRouteProvider const&,
        NativePlaybackVolumeProvider const&,
        NativePlaybackComparisonChannelVolumeProvider const&)
        -> NativePlaybackResult
    {
        size_t invocationIndex = 0;
        {
            std::lock_guard const lock(stateMutex);
            startFrames.push_back(request.startFrame);
            invocationIndex = startFrames.size();
            stateCv.notify_all();
        }

        if (invocationIndex == 1)
        {
            progressCallback(
                NativePlaybackDetail::MakeTransportProgress(
                    "Playback Progress",
                    "fake",
                    "playing",
                    "fake_backend",
                    "stereo",
                    "artifact",
                    {},
                    4800,
                    96000,
                    48000));

            while (!stopRequested.load())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        NativePlaybackResult result;
        result.backend = "fake_backend";
        result.layout = "stereo";
        result.sessionKind = "artifact";
        result.sampleRate = 48000;
        result.frameCount = 96000;
        result.playbackPositionFrames = request.startFrame;
        result.playbackPositionSeconds =
            NativePlaybackDetail::FramesToPlaybackSeconds(
                request.startFrame,
                static_cast<uint32_t>(result.sampleRate));
        result.durationSeconds = 2.0;
        result.stopped = invocationIndex == 1;
        return result;
    });

NativePlaybackService service;
NativePlaybackRequest request;
request.audioPath = L"track.wav";

service.Play(request);

{
    std::unique_lock lock(stateMutex);
    Assert::IsTrue(stateCv.wait_for(
        lock,
        std::chrono::seconds(2),
        [&]()
        {
            return startFrames.size() >= 1;
        }));
}

service.Pause();
Assert::IsTrue(WaitForCondition(
    std::chrono::seconds(2),
    [&]()
    {
        return service.IsPaused();
    }));

service.SeekToSeconds(0.5);
service.Resume();

{
    std::unique_lock lock(stateMutex);
    Assert::IsTrue(stateCv.wait_for(
        lock,
        std::chrono::seconds(2),
        [&]()
        {
            return startFrames.size() >= 2;
        }));
}

Assert::AreEqual(static_cast<size_t>(2), startFrames.size());
Assert::AreEqual(static_cast<int64_t>(0), startFrames[0]);
Assert::AreEqual(static_cast<int64_t>(24000), startFrames[1]);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(StopWhilePausedCompletesThePausedPlaybackSnapshot)
{
    std::mutex stateMutex;
    std::condition_variable stateCv;
    bool progressObserved = false;
    int completionCount = 0;
    NativePlaybackResult completionResult;

    ScopedNativePlaybackRunner runner(
        [&](NativePlaybackRequest const& request,
            std::atomic_bool const& stopRequested,
            NativePlaybackProgressCallback const& progressCallback,
            NativePlaybackComparisonRouteProvider const&,
            NativePlaybackVolumeProvider const&,
            NativePlaybackComparisonChannelVolumeProvider const&)
            -> NativePlaybackResult
        {
            (void)request;
            progressCallback(
                NativePlaybackDetail::MakeTransportProgress(
                    "Playback Progress",
                    "fake",
                    "playing",
                    "fake_backend",
                    "stereo",
                    "artifact",
                    {},
                    12000,
                    96000,
                    48000));

            {
                std::lock_guard const lock(stateMutex);
                progressObserved = true;
                stateCv.notify_all();
            }

            while (!stopRequested.load())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }

            NativePlaybackResult result;
            result.backend = "fake_backend";
            result.layout = "stereo";
            result.sessionKind = "artifact";
            result.sampleRate = 48000;
            result.frameCount = 96000;
            result.playbackPositionFrames = 12000;
            result.playbackPositionSeconds = 0.25;
            result.durationSeconds = 2.0;
            result.stopped = true;
            return result;
        });

    NativePlaybackService service;
    NativePlaybackRequest request;
    request.audioPath = L"track.wav";

    service.Play(
        request,
        {},
        [&](NativePlaybackResult const& result)
        {
            std::lock_guard const lock(stateMutex);
            ++completionCount;
            completionResult = result;
            stateCv.notify_all();
        });

    {
        std::unique_lock lock(stateMutex);
        Assert::IsTrue(stateCv.wait_for(
            lock,
            std::chrono::seconds(2),
            [&]()
            {
                return progressObserved;
            }));
    }

    service.Pause();
    Assert::IsTrue(WaitForCondition(
        std::chrono::seconds(2),
        [&]()
        {
            return service.IsPaused();
        }));

    service.Stop();

    {
        std::unique_lock lock(stateMutex);
        Assert::IsTrue(stateCv.wait_for(
            lock,
            std::chrono::seconds(2),
            [&]()
            {
                return completionCount == 1;
            }));
    }

    Assert::AreEqual(1, completionCount);
    Assert::IsTrue(completionResult.stopped);
    Assert::AreEqual(static_cast<int64_t>(12000), completionResult.playbackPositionFrames);
    Assert::AreEqual(static_cast<int64_t>(96000), completionResult.frameCount);
    Assert::IsTrue(completionResult.backend == "fake_backend");
}

TEST_METHOD(PlaybackFailurePublishesFailureProgressAndClearsActiveState)
{
    std::mutex stateMutex;
    std::condition_variable stateCv;
    bool failureObserved = false;
    NativePlaybackProgress failureProgress;
    int completionCount = 0;

    ScopedNativePlaybackRunner runner(
        [&](NativePlaybackRequest const& request,
            std::atomic_bool const& stopRequested,
            NativePlaybackProgressCallback const& progressCallback,
            NativePlaybackComparisonRouteProvider const&,
            NativePlaybackVolumeProvider const&,
            NativePlaybackComparisonChannelVolumeProvider const&)
            -> NativePlaybackResult
        {
            (void)request;
            (void)stopRequested;
            progressCallback(
                NativePlaybackDetail::MakeTransportProgress(
                    "Playback Progress",
                    "fake",
                    "playing",
                    "fake_backend",
                    "stereo",
                    "artifact",
                    {},
                    4096,
                    96000,
                    48000));

            throw std::runtime_error("simulated renderer failure");
        });

    NativePlaybackService service;
    NativePlaybackRequest request;
    request.audioPath = L"track.wav";

    service.Play(
        request,
        [&](NativePlaybackProgress const& progress)
        {
            if (progress.headline != "Playback Failed")
            {
                return;
            }

            std::lock_guard const lock(stateMutex);
            failureObserved = true;
            failureProgress = progress;
            stateCv.notify_all();
        },
        [&](NativePlaybackResult const&)
        {
            std::lock_guard const lock(stateMutex);
            ++completionCount;
            stateCv.notify_all();
        });

    {
        std::unique_lock lock(stateMutex);
        Assert::IsTrue(stateCv.wait_for(
            lock,
            std::chrono::seconds(2),
            [&]()
            {
                return failureObserved;
            }));
    }

    Assert::IsTrue(failureProgress.headline == "Playback Failed");
    Assert::IsTrue(failureProgress.phase == "playback");
    Assert::IsTrue(failureProgress.severity == "error");
    Assert::IsTrue(failureProgress.detail.find("simulated renderer failure") != std::string::npos);
    Assert::AreEqual(0, completionCount);
    Assert::IsFalse(service.IsPlaying());
    Assert::IsFalse(service.IsPaused());
    Assert::IsFalse(service.IsComparisonPlaybackActive());
}
}
;
}
