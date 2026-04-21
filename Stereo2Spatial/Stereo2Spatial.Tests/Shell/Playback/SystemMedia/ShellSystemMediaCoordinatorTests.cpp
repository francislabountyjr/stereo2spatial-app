#include "Shell/Playback/SystemMedia/ShellSystemMediaCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSystemMediaCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(NoTrackContextDisablesTransportAndClearsPreviousDisplay)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SelectedTrackFallbackBuildsMetadataAndTimelinePlan)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(RepeatedMetadataSkipsDisplayUpdatesButKeepsTransportStateCurrent)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(NoTrackContextDisablesTransportAndClearsPreviousDisplay){
                                                ShellSystemMediaCoordinator coordinator;
ShellSystemMediaUpdateRequest request;
request.playbackState.nowPlayingTitle = L"Atlas";
request.playbackState.nowPlayingKind = L"spatial";
request.playbackState.transportState = L"playing";
request.playbackState.busy = true;
request.playbackState.canPause = true;
request.selectedTrack = ShellSystemMediaSelectedTrack{
    .title = L"Atlas",
};
request.seekPositionSeconds = 12.0;
request.hasSelectedTrack = true;
request.canPlayNext = true;

auto plan = coordinator.BuildUpdatePlan(request);

Assert::IsTrue(plan.enabled);
Assert::IsTrue(plan.updateDisplay);

plan = coordinator.BuildUpdatePlan(ShellSystemMediaUpdateRequest{});
Assert::IsFalse(plan.enabled);
Assert::IsTrue(plan.clearDisplay);
Assert::IsFalse(plan.updateDisplay);
Assert::IsFalse(plan.updateTimeline);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SelectedTrackFallbackBuildsMetadataAndTimelinePlan)
{
    ShellSystemMediaCoordinator coordinator;
    ShellSystemMediaUpdateRequest request;
    request.playbackState.transportState = L"paused";
    request.playbackState.positionSeconds = 8.0;
    request.playbackState.durationSeconds = 20.0;
    request.playbackState.busy = true;
    request.playbackState.canResume = true;
    request.selectedTrack = ShellSystemMediaSelectedTrack{
        .title = L"Neon",
        .artist = {},
        .albumTitle = L"Night Shift",
    };
    request.seekPositionSeconds = 9.5;
    request.hasSelectedTrack = true;
    request.canPlayNext = true;
    request.canPlayPrevious = true;

    auto plan = coordinator.BuildUpdatePlan(request);

    Assert::IsTrue(plan.enabled);
    Assert::IsTrue(plan.updateDisplay);
    Assert::IsTrue(plan.updateTimeline);
    Assert::IsTrue(plan.playEnabled);
    Assert::IsFalse(plan.pauseEnabled);
    Assert::IsTrue(plan.stopEnabled);
    Assert::IsTrue(plan.nextEnabled);
    Assert::IsTrue(plan.previousEnabled);
    Assert::AreEqual<int>(
        static_cast<int>(ShellSystemMediaPlaybackStatus::Paused),
        static_cast<int>(plan.playbackStatus));
    Assert::AreEqual(L"Neon", plan.title.c_str());
    Assert::AreEqual(L"source", plan.kind.c_str());
    Assert::AreEqual(L"Stereo2Spatial source track", plan.artist.c_str());
    Assert::AreEqual(L"Night Shift", plan.albumTitle.c_str());
    Assert::AreEqual(20.0, plan.timelineDurationSeconds, 0.001);
    Assert::AreEqual(9.5, plan.timelinePositionSeconds, 0.001);
}

TEST_METHOD(RepeatedMetadataSkipsDisplayUpdatesButKeepsTransportStateCurrent)
{
    ShellSystemMediaCoordinator coordinator;
    ShellSystemMediaUpdateRequest request;
    request.playbackState.nowPlayingTitle = L"Pulse";
    request.playbackState.nowPlayingKind = L"comparison";
    request.playbackState.transportState = L"starting";
    request.playbackState.positionSeconds = 2.0;
    request.playbackState.durationSeconds = 10.0;
    request.playbackState.busy = true;
    request.playbackState.canPause = true;
    request.selectedTrack = ShellSystemMediaSelectedTrack{
        .title = L"Pulse",
        .artist = L"Artist",
        .albumTitle = L"Record",
    };
    request.seekPositionSeconds = 2.0;
    request.hasSelectedTrack = true;

    auto plan = coordinator.BuildUpdatePlan(request);
    Assert::IsTrue(plan.updateDisplay);
    Assert::AreEqual<int>(
        static_cast<int>(ShellSystemMediaPlaybackStatus::Changing),
        static_cast<int>(plan.playbackStatus));

    request.playbackState.transportState = L"playing";
    request.playbackState.canPause = true;
    request.playbackState.canResume = false;
    request.seekPositionSeconds = 3.0;
    plan = coordinator.BuildUpdatePlan(request);

    Assert::IsFalse(plan.updateDisplay);
    Assert::IsTrue(plan.updateTimeline);
    Assert::AreEqual<int>(
        static_cast<int>(ShellSystemMediaPlaybackStatus::Playing),
        static_cast<int>(plan.playbackStatus));
    Assert::AreEqual(3.0, plan.timelinePositionSeconds, 0.001);
}
}
;
}
