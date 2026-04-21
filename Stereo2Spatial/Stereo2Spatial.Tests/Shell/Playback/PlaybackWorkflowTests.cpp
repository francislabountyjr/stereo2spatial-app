#include "Shell/Playback/PlaybackWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(StartPlaybackRoutesToDriverAndStopsInactiveReplacementService)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(StartPlaybackSuppressesStaleCallbacksAfterReplacement)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PauseResumeStopSeekAndSwapDispatchToActiveRuntime)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(StartPlaybackRoutesToDriverAndStopsInactiveReplacementService){
                                                ShellPlaybackWorkflow workflow;
int nativePlayCount = 0;
int managedPlayCount = 0;
int nativeStopCount = 0;
int managedStopCount = 0;
int trackedPlaybackCount = 0;
int clearedPlaybackCount = 0;
ShellPlaybackDriver lastTrackedDriver = ShellPlaybackDriver::None;
ShellPlaybackDriver lastClearedDriver = ShellPlaybackDriver::None;
std::wstring lastTrackedAudioPath;

ShellPlaybackRuntime runtime{
    .playNative =
        [&](NativePlaybackRequest const&, NativePlaybackProgressCallback const&, NativePlaybackCompletionCallback const&)
    {
        ++nativePlayCount;
    },
    .playManaged =
        [&](NativePlaybackRequest const&, NativePlaybackProgressCallback const&, NativePlaybackCompletionCallback const&)
    {
        ++managedPlayCount;
    },
    .recordActivePlayback =
        [&](ShellPlaybackDriver const driver, NativePlaybackRequest const& request)
    {
        ++trackedPlaybackCount;
        lastTrackedDriver = driver;
        lastTrackedAudioPath = request.audioPath.native();
    },
    .clearActivePlayback =
        [&](ShellPlaybackDriver const driver)
    {
        ++clearedPlaybackCount;
        lastClearedDriver = driver;
    },
    .stopNative = [&]()
    { ++nativeStopCount; },
    .stopManaged = [&]()
    { ++managedStopCount; },
    .nativePlaying = []()
    { return false; },
    .nativePaused = []()
    { return false; },
    .managedPlaying = []()
    { return true; },
    .managedPaused = []()
    { return false; },
};

ShellPlaybackStartDecision decision;
decision.accepted = true;
decision.driver = ShellPlaybackDriver::Native;
decision.request.audioPath = LR"(C:\library\atlas.wav)";

workflow.StartPlayback(
    decision,
    false,
    runtime,
    [](std::function<void()> work)
    { work(); },
    [](NativePlaybackProgress const&) {},
    [](NativePlaybackResult const&) {});

Assert::AreEqual(1, nativePlayCount);
Assert::AreEqual(0, managedPlayCount);
Assert::AreEqual(0, nativeStopCount);
Assert::AreEqual(1, managedStopCount);
Assert::AreEqual(1, trackedPlaybackCount);
Assert::AreEqual(static_cast<int>(ShellPlaybackDriver::Native), static_cast<int>(lastTrackedDriver));
Assert::AreEqual(LR"(C:\library\atlas.wav)", lastTrackedAudioPath.c_str());
Assert::AreEqual(1, clearedPlaybackCount);
Assert::AreEqual(static_cast<int>(ShellPlaybackDriver::WindowsMedia), static_cast<int>(lastClearedDriver));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(StartPlaybackSuppressesStaleCallbacksAfterReplacement)
{
    ShellPlaybackWorkflow workflow;
    NativePlaybackProgressCallback firstProgress;
    NativePlaybackCompletionCallback firstCompletion;
    NativePlaybackProgressCallback secondProgress;
    NativePlaybackCompletionCallback secondCompletion;
    int deliveredProgressCount = 0;
    int deliveredCompletionCount = 0;
    int clearedPlaybackCount = 0;
    std::wstring lastHeadline;
    double lastCompletionSeconds = 0.0;
    ShellPlaybackDriver lastClearedDriver = ShellPlaybackDriver::None;

    ShellPlaybackRuntime runtime{
        .playNative =
            [&](NativePlaybackRequest const&, NativePlaybackProgressCallback const& progressCallback, NativePlaybackCompletionCallback const& completionCallback)
        {
            secondProgress = progressCallback;
            secondCompletion = completionCallback;
        },
        .playManaged =
            [&](NativePlaybackRequest const&, NativePlaybackProgressCallback const& progressCallback, NativePlaybackCompletionCallback const& completionCallback)
        {
            firstProgress = progressCallback;
            firstCompletion = completionCallback;
        },
        .clearActivePlayback =
            [&](ShellPlaybackDriver const driver)
        {
            ++clearedPlaybackCount;
            lastClearedDriver = driver;
        },
        .nativePlaying = []()
        { return false; },
        .nativePaused = []()
        { return false; },
        .managedPlaying = []()
        { return false; },
        .managedPaused = []()
        { return false; },
    };

    auto const dispatcher = [](std::function<void()> work)
    {
        work();
    };
    auto const progressSink = [&](NativePlaybackProgress const& progress)
    {
        ++deliveredProgressCount;
        lastHeadline = std::wstring(progress.headline.begin(), progress.headline.end());
    };
    auto const completionSink = [&](NativePlaybackResult const& result)
    {
        ++deliveredCompletionCount;
        lastCompletionSeconds = result.durationSeconds;
    };

    ShellPlaybackStartDecision firstDecision;
    firstDecision.accepted = true;
    firstDecision.driver = ShellPlaybackDriver::WindowsMedia;
    firstDecision.request.audioPath = LR"(C:\library\first.wav)";
    workflow.StartPlayback(firstDecision, false, runtime, dispatcher, progressSink, completionSink);

    ShellPlaybackStartDecision secondDecision;
    secondDecision.accepted = true;
    secondDecision.driver = ShellPlaybackDriver::Native;
    secondDecision.request.audioPath = LR"(C:\library\second.wav)";
    workflow.StartPlayback(secondDecision, false, runtime, dispatcher, progressSink, completionSink);

    firstProgress(NativePlaybackProgress{.headline = "stale"});
    firstCompletion(NativePlaybackResult{.durationSeconds = 1.0});
    Assert::AreEqual(0, deliveredProgressCount);
    Assert::AreEqual(0, deliveredCompletionCount);

    secondProgress(NativePlaybackProgress{.headline = "current"});
    secondCompletion(NativePlaybackResult{.durationSeconds = 4.5});
    Assert::AreEqual(1, deliveredProgressCount);
    Assert::AreEqual(1, deliveredCompletionCount);
    Assert::AreEqual(1, clearedPlaybackCount);
    Assert::AreEqual(static_cast<int>(ShellPlaybackDriver::Native), static_cast<int>(lastClearedDriver));
    Assert::AreEqual(L"current", lastHeadline.c_str());
    Assert::AreEqual(4.5, lastCompletionSeconds, 0.001);
}

TEST_METHOD(PauseResumeStopSeekAndSwapDispatchToActiveRuntime)
{
    ShellPlaybackWorkflow workflow;
    int nativePauseCount = 0;
    int nativeResumeCount = 0;
    int nativeStopCount = 0;
    int nativeSwapCount = 0;
    int managedPauseCount = 0;
    int managedResumeCount = 0;
    int managedStopCount = 0;
    int clearedPlaybackCount = 0;
    double nativeSeekSeconds = -1.0;
    double managedSeekSeconds = -1.0;

    ShellPlaybackRuntime runtime{
        .clearActivePlayback =
            [&](ShellPlaybackDriver)
        {
            ++clearedPlaybackCount;
        },
        .pauseNative = [&]()
        { ++nativePauseCount; },
        .pauseManaged = [&]()
        { ++managedPauseCount; },
        .resumeNative = [&]()
        { ++nativeResumeCount; },
        .resumeManaged = [&]()
        { ++managedResumeCount; },
        .stopNative = [&]()
        { ++nativeStopCount; },
        .stopManaged = [&]()
        { ++managedStopCount; },
        .seekNative = [&](double positionSeconds)
        { nativeSeekSeconds = positionSeconds; },
        .seekManaged = [&](double positionSeconds)
        { managedSeekSeconds = positionSeconds; },
        .nativeComparisonPlaybackActive = []()
        { return true; },
        .swapNativeComparisonSides = [&]()
        { ++nativeSwapCount; },
    };

    workflow.PausePlayback(ShellPlaybackDriver::Native, runtime);
    workflow.ResumePlayback(ShellPlaybackDriver::Native, runtime);
    workflow.StopPlayback(ShellPlaybackDriver::Native, runtime);
    workflow.SeekPlayback(ShellPlaybackDriver::Native, runtime, 3.25);
    Assert::IsTrue(workflow.SwapActiveComparisonSides(true, runtime));

    workflow.PausePlayback(ShellPlaybackDriver::WindowsMedia, runtime);
    workflow.ResumePlayback(ShellPlaybackDriver::WindowsMedia, runtime);
    workflow.StopPlayback(ShellPlaybackDriver::WindowsMedia, runtime);
    workflow.SeekPlayback(ShellPlaybackDriver::WindowsMedia, runtime, 7.5);

    Assert::AreEqual(1, nativePauseCount);
    Assert::AreEqual(1, nativeResumeCount);
    Assert::AreEqual(1, nativeStopCount);
    Assert::AreEqual(1, managedPauseCount);
    Assert::AreEqual(1, managedResumeCount);
    Assert::AreEqual(1, managedStopCount);
    Assert::AreEqual(2, clearedPlaybackCount);
    Assert::AreEqual(1, nativeSwapCount);
    Assert::AreEqual(3.25, nativeSeekSeconds, 0.001);
    Assert::AreEqual(7.5, managedSeekSeconds, 0.001);
}
}
;
}
