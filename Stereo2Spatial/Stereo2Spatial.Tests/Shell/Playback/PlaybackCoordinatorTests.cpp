#include "Shell/Playback/PlaybackCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BeginTrackPlaybackBuildsComparisonSessionState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SimulatedPlaybackSupportsPauseResumeSeekAndStop)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ProgressUpdatesBackendSummaryAndFailureState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(CompletionClearsBusyStateAndNormalizesRoute)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveContinuationModeFallsBackToAvailableArtifact)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(BeginTrackPlaybackBuildsComparisonSessionState){
                                                                        ShellPlaybackCoordinator coordinator;

auto const decision = coordinator.BeginTrackPlayback(
    ShellPlaybackTrack{
        .trackId = 42,
        .title = L"Atlas",
        .sourcePath = LR"(C:\library\atlas.wav)",
        .spatialPath = LR"(C:\outputs\atlas_spatial.wav)",
        .binauralPath = LR"(C:\outputs\atlas_binaural.wav)",
        .canPlaySource = true,
        .canPlaySpatial = true,
        .canPlayBinaural = true,
        .canPlayComparison = true,
    },
    ShellLibraryPlaybackMode::Comparison,
    false);

Assert::IsTrue(decision.accepted);
Assert::AreEqual(
    static_cast<int>(ShellPlaybackDriver::Native),
    static_cast<int>(decision.driver));
Assert::AreEqual(L"Atlas", coordinator.State().nowPlayingTitle.c_str());
Assert::AreEqual(L"comparison", coordinator.State().nowPlayingKind.c_str());
Assert::AreEqual(L"starting", coordinator.State().transportState.c_str());
Assert::AreEqual(
    LR"(C:\library\atlas.wav)",
    decision.request.comparisonSourceAudioPath.wstring().c_str());
Assert::AreEqual(
    LR"(C:\outputs\atlas_binaural.wav)",
    decision.request.comparisonBinauralAudioPath.wstring().c_str());
Assert::AreEqual("source_left_binaural_right", decision.request.comparisonRouteId.c_str());
Assert::AreEqual(
    L"Starting live compare session playback for 'Atlas'.",
    decision.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SimulatedPlaybackSupportsPauseResumeSeekAndStop)
{
    ShellPlaybackCoordinator coordinator;

    auto const decision = coordinator.BeginTrackPlayback(
        ShellPlaybackTrack{
            .trackId = 7,
            .title = L"Neon",
            .sourcePath = LR"(C:\library\neon.wav)",
            .canPlaySource = true,
        },
        ShellLibraryPlaybackMode::Source,
        true);

    Assert::IsTrue(decision.accepted);
    Assert::IsTrue(coordinator.State().busy);
    Assert::AreEqual(L"playing", coordinator.State().transportState.c_str());
    Assert::IsTrue(coordinator.State().CanPause());
    Assert::IsTrue(coordinator.State().CanSeek());
    Assert::AreEqual(
        L"Simulated playback for packaged UI automation.",
        coordinator.State().backendSummary.c_str());

    Assert::IsTrue(coordinator.QueueSeek(3.5));
    auto const pendingSeek = coordinator.BeginPendingSeek();
    Assert::IsTrue(pendingSeek.has_value());
    Assert::AreEqual(3.5, *pendingSeek, 0.001);
    Assert::AreEqual(L"Seeking...", coordinator.State().statusSummary.c_str());

    coordinator.ApplyImmediateSeekPosition(3.5);
    coordinator.ApplySimulatedPause();
    Assert::AreEqual(L"paused", coordinator.State().transportState.c_str());
    Assert::IsTrue(coordinator.State().CanResume());

    coordinator.ApplySimulatedResume();
    Assert::AreEqual(L"playing", coordinator.State().transportState.c_str());
    Assert::IsTrue(coordinator.State().CanPause());

    auto const stopResult = coordinator.BuildSimulatedStopResult();
    Assert::IsTrue(stopResult.stopped);
    Assert::AreEqual(3.5, stopResult.playbackPositionSeconds, 0.001);
}

TEST_METHOD(ProgressUpdatesBackendSummaryAndFailureState)
{
    ShellPlaybackCoordinator coordinator;
    auto const startDecision = coordinator.BeginTrackPlayback(
        ShellPlaybackTrack{
            .trackId = 19,
            .title = L"Pulse",
            .sourcePath = LR"(C:\library\pulse.wav)",
            .canPlaySource = true,
        },
        ShellLibraryPlaybackMode::Source,
        false);
    Assert::IsTrue(startDecision.accepted);

    coordinator.ApplyProgress(
        NativePlaybackProgress{
            .headline = "",
            .transportState = "playing",
            .backend = "wasapi",
            .layout = "stereo",
            .sessionKind = "artifact",
            .positionSeconds = 1.25,
            .durationSeconds = 9.75,
            .canPause = true,
            .canResume = false,
            .canSeek = true,
        });

    Assert::IsTrue(coordinator.State().busy);
    Assert::AreEqual(L"Backend: wasapi | Layout: stereo", coordinator.State().backendSummary.c_str());
    Assert::AreEqual(L"Playing.", coordinator.State().statusSummary.c_str());

    coordinator.ApplyProgress(
        NativePlaybackProgress{
            .headline = "Playback Failed",
            .detail = "device lost",
        });

    Assert::IsFalse(coordinator.State().busy);
    Assert::AreEqual(
        static_cast<int>(ShellPlaybackDriver::None),
        static_cast<int>(coordinator.State().activeDriver));
    Assert::AreEqual(L"failed", coordinator.State().transportState.c_str());
    Assert::AreEqual(L"Couldn't play this track.", coordinator.State().statusSummary.c_str());
    Assert::AreEqual(L"", coordinator.State().backendSummary.c_str());
}

TEST_METHOD(CompletionClearsBusyStateAndNormalizesRoute)
{
    ShellPlaybackCoordinator coordinator;
    auto const startDecision = coordinator.BeginTrackPlayback(
        ShellPlaybackTrack{
            .trackId = 81,
            .title = L"Orbit",
            .sourcePath = LR"(C:\library\orbit.wav)",
            .binauralPath = LR"(C:\outputs\orbit_binaural.wav)",
            .canPlaySource = true,
            .canPlayBinaural = true,
            .canPlayComparison = true,
        },
        ShellLibraryPlaybackMode::Comparison,
        false);
    Assert::IsTrue(startDecision.accepted);

    coordinator.ApplyCompletion(
        NativePlaybackResult{
            .comparisonRouteId = "binaural_left_source_right",
            .durationSeconds = 5.0,
            .playbackPositionSeconds = 7.0,
        });

    Assert::IsFalse(coordinator.State().busy);
    Assert::AreEqual(
        static_cast<int>(ShellPlaybackDriver::None),
        static_cast<int>(coordinator.State().activeDriver));
    Assert::AreEqual(L"completed", coordinator.State().transportState.c_str());
    Assert::AreEqual(7.0, coordinator.State().durationSeconds, 0.001);
    Assert::AreEqual(L"binaural_left_source_right", coordinator.State().comparisonRouteId.c_str());
    Assert::AreEqual(
        L"Select a track in the library to start playback.",
        coordinator.State().statusSummary.c_str());
}

TEST_METHOD(ResolveContinuationModeFallsBackToAvailableArtifact)
{
    Assert::AreEqual(
        static_cast<int>(ShellLibraryPlaybackMode::Spatial),
        static_cast<int>(ShellPlaybackCoordinator::ResolveContinuationMode(
            L"spatial",
            true,
            true,
            true)));
    Assert::AreEqual(
        static_cast<int>(ShellLibraryPlaybackMode::Source),
        static_cast<int>(ShellPlaybackCoordinator::ResolveContinuationMode(
            L"spatial",
            false,
            true,
            true)));
    Assert::AreEqual(
        static_cast<int>(ShellLibraryPlaybackMode::Comparison),
        static_cast<int>(ShellPlaybackCoordinator::ResolveContinuationMode(
            L"comparison",
            true,
            true,
            true)));
    Assert::AreEqual(
        static_cast<int>(ShellLibraryPlaybackMode::Source),
        static_cast<int>(ShellPlaybackCoordinator::ResolveContinuationMode(
            L"comparison",
            true,
            true,
            false)));
}
}
;
}
