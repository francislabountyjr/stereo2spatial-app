#include "Shell/Playback/PlaybackPanePresenter.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
::Stereo2Spatial::LibraryTrackSnapshot MakePlaybackPaneTrack(
    int64_t const trackId,
    std::wstring const& title,
    bool const hasSpatial,
    bool const hasBinaural)
{
    ::Stereo2Spatial::LibraryTrackSnapshot track;
    track.trackId = trackId;
    track.title = title;
    track.pathText = LR"(C:\library\track.wav)";
    track.artist = L"Artist";
    track.albumTitle = L"Album";
    track.hasSpatial = hasSpatial;
    track.hasBinaural = hasBinaural;
    if (hasSpatial)
    {
        track.spatialPath = LR"(C:\outputs\track_spatial.wav)";
    }
    if (hasBinaural)
    {
        track.binauralPath = LR"(C:\outputs\track_binaural.wav)";
    }
    return track;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackPanePresenterTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildPlaybackPanePresentationStateReflectsSelectionAndPlayback)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildPlaybackPanePresentationStateDefaultsToIdlePresentation)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackPanePropertyNamesCoverPlaybackBindings)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(BuildPlaybackPanePresentationStateReflectsSelectionAndPlayback){
                                                ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
coordinator.RestorePersistedVolumes(82.0, 55.0, 45.0);
auto const decision = coordinator.BeginTrackPlayback(
    ::Stereo2Spatial::ShellPlaybackTrack{
        .trackId = 7,
        .title = L"Pulse",
        .sourcePath = LR"(C:\library\pulse.wav)",
        .binauralPath = LR"(C:\outputs\pulse_binaural.wav)",
        .canPlaySource = true,
        .canPlayBinaural = true,
        .canPlayComparison = true,
    },
    ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison,
    true);
Assert::IsTrue(decision.accepted);
coordinator.ApplyImmediateSeekPosition(4.25);

auto const tracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
    MakePlaybackPaneTrack(7, L"Pulse", false, true),
    MakePlaybackPaneTrack(8, L"Atlas", true, true),
};
auto const state = ::Stereo2Spatial::BuildPlaybackPanePresentationState(
    ::Stereo2Spatial::ShellPlaybackPanePresentationContext{
        .playbackPresentation =
            ::Stereo2Spatial::ShellPlaybackPresentationContext{
                .playbackCoordinator = &coordinator,
                .projectedTracks = &tracks,
                .totalProjectedTrackCount = tracks.size(),
                .selectedTrackId = 7,
            },
        .selectedLibraryTrackDetails =
            ::Stereo2Spatial::ShellSelectedLibraryTrackDetails{
                .title = L"Pulse",
                .browseSummary = L"Artist | Album",
                .summary = L"48 kHz | stereo",
                .pathText = LR"(C:\library\pulse.wav)",
                .badgeText = L"Binaural ready",
            },
    });

Assert::AreEqual(L"Pulse", state.selectedLibraryTrackTitle.c_str());
Assert::AreEqual(L"Artist | Album", state.selectedLibraryTrackSummary.c_str());
Assert::AreEqual(L"48 kHz | stereo", state.selectedLibraryTrackTechnicalSummary.c_str());
Assert::AreEqual(LR"(C:\library\pulse.wav)", state.selectedLibraryTrackPath.c_str());
Assert::AreEqual(L"Binaural ready", state.selectedLibraryTrackBadge.c_str());
Assert::IsFalse(state.canPlayPreviousTrack);
Assert::IsTrue(state.canPlayNextTrack);
Assert::IsTrue(state.canSwapPlaybackComparisonRoute);
Assert::IsTrue(state.canPausePlayback);
Assert::IsFalse(state.canResumePlayback);
Assert::IsTrue(state.canSeekPlayback);
Assert::IsTrue(state.canStopPlayback);
Assert::AreEqual(
    L"Now playing 'Pulse' as live compare session.",
    state.playbackSessionSummary.c_str());
Assert::AreEqual(L"Playing compare.", state.playbackStatusSummary.c_str());
Assert::AreEqual(
    L"Compare route: left ear = source left, right ear = binaural right.",
    state.playbackRouteSummary.c_str());
Assert::IsTrue(state.comparisonPlaybackControlsVisible);
Assert::AreEqual(4.25, state.playbackSeekPositionSeconds, 0.001);
Assert::AreEqual(10.0, state.playbackSeekMaximumSeconds, 0.001);
Assert::AreEqual(L"0:04 / 0:10  |  Playing", state.playbackTransportSummary.c_str());
Assert::AreEqual(82.0, state.playbackVolumePercent, 0.001);
Assert::AreEqual(L"82%", state.playbackVolumeSummary.c_str());
Assert::AreEqual(55.0, state.comparisonLeftVolumePercent, 0.001);
Assert::AreEqual(L"55%", state.comparisonLeftVolumeSummary.c_str());
Assert::AreEqual(45.0, state.comparisonRightVolumePercent, 0.001);
Assert::AreEqual(L"45%", state.comparisonRightVolumeSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildPlaybackPanePresentationStateDefaultsToIdlePresentation)
{
    auto const state = ::Stereo2Spatial::BuildPlaybackPanePresentationState(
        ::Stereo2Spatial::ShellPlaybackPanePresentationContext{});

    Assert::AreEqual(L"No library track selected", state.selectedLibraryTrackTitle.c_str());
    Assert::AreEqual(
        L"Select a track to see playback details.",
        state.selectedLibraryTrackSummary.c_str());
    Assert::AreEqual(L"No track selected", state.selectedLibraryTrackBadge.c_str());
    Assert::IsFalse(state.canPausePlayback);
    Assert::IsFalse(state.canStopPlayback);
    Assert::AreEqual(
        L"Select a track in the library to start playback.",
        state.playbackSessionSummary.c_str());
    Assert::AreEqual(
        L"Select a track to start playback.",
        state.playbackStatusSummary.c_str());
    Assert::AreEqual(L"Compare unavailable.", state.playbackRouteSummary.c_str());
    Assert::IsFalse(state.comparisonPlaybackControlsVisible);
    Assert::AreEqual(0.0, state.playbackSeekPositionSeconds, 0.001);
    Assert::AreEqual(1.0, state.playbackSeekMaximumSeconds, 0.001);
    Assert::AreEqual(L"0:00 / 0:00  |  Idle", state.playbackTransportSummary.c_str());
    Assert::AreEqual(100.0, state.playbackVolumePercent, 0.001);
    Assert::AreEqual(L"100%", state.playbackVolumeSummary.c_str());
}

TEST_METHOD(PlaybackPanePropertyNamesCoverPlaybackBindings)
{
    auto const& propertyNames = ::Stereo2Spatial::PlaybackPanePropertyNames();
    Assert::AreEqual(static_cast<size_t>(25), propertyNames.size());
    Assert::IsTrue(std::find(
                       propertyNames.begin(),
                       propertyNames.end(),
                       std::wstring_view{L"SelectedLibraryTrackTitle"}) != propertyNames.end());
    Assert::IsTrue(std::find(
                       propertyNames.begin(),
                       propertyNames.end(),
                       std::wstring_view{L"PlaybackRouteSummary"}) != propertyNames.end());
    Assert::IsTrue(std::find(
                       propertyNames.begin(),
                       propertyNames.end(),
                       std::wstring_view{L"ComparisonRightVolumeSummary"}) != propertyNames.end());
    Assert::IsTrue(std::find(
                       propertyNames.begin(),
                       propertyNames.end(),
                       std::wstring_view{L"PlaybackBackendSummary"}) == propertyNames.end());
}
}
;
}
