#include "Shell/Playback/PlaybackPresentation.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
::Stereo2Spatial::LibraryTrackSnapshot MakeTrack(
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
TEST_CLASS(ShellPlaybackPresentationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SelectedPlaybackCapabilityChecksUseProjectedSnapshot)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SelectedPlaybackCapabilityChecksFallBackWhenTrackIsNotProjected)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(CanPlayAdjacentPlaybackTrackUsesBusyNowPlayingTrack)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackSummariesReuseCoordinatorState)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(BuildPlaybackSystemMediaUpdateRequestPublishesTrackMetadataAndSeekState)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(SelectedPlaybackCapabilityChecksUseProjectedSnapshot){
                                                                        ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
auto const tracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
    MakeTrack(7, L"Atlas", true, true),
};
auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{};
context.playbackCoordinator = &coordinator;
context.projectedTracks = &tracks;
context.totalProjectedTrackCount = tracks.size();
context.selectedTrackId = 7;

Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackSource(context));
Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackSpatial(context));
Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackBinaural(context));
Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackComparison(context));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SelectedPlaybackCapabilityChecksFallBackWhenTrackIsNotProjected)
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    auto const tracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{};
    auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{};
    context.playbackCoordinator = &coordinator;
    context.projectedTracks = &tracks;
    context.totalProjectedTrackCount = 1;
    context.selectedTrackId = 17;
    context.selectedTrackFallback = ::Stereo2Spatial::ShellPlaybackSelectedTrackMetadata{};
    context.selectedTrackFallback->trackId = 17;
    context.selectedTrackFallback->title = L"Fallback";
    context.selectedTrackFallback->canPlaySource = true;
    context.selectedTrackFallback->canPlayComparison = true;

    Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackSource(context));
    Assert::IsFalse(::Stereo2Spatial::CanPlaySelectedPlaybackSpatial(context));
    Assert::IsFalse(::Stereo2Spatial::CanPlaySelectedPlaybackBinaural(context));
    Assert::IsTrue(::Stereo2Spatial::CanPlaySelectedPlaybackComparison(context));
}

TEST_METHOD(CanPlayAdjacentPlaybackTrackUsesBusyNowPlayingTrack)
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    auto const decision = coordinator.BeginTrackPlayback(
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 2,
            .title = L"Orbit",
            .sourcePath = LR"(C:\library\orbit.wav)",
            .canPlaySource = true,
        },
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        true);
    Assert::IsTrue(decision.accepted);

    auto const tracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
        MakeTrack(1, L"Atlas", false, false),
        MakeTrack(2, L"Orbit", false, false),
    };
    auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{};
    context.playbackCoordinator = &coordinator;
    context.projectedTracks = &tracks;
    context.totalProjectedTrackCount = 3;
    context.selectedTrackId = 1;

    Assert::IsTrue(::Stereo2Spatial::CanPlayAdjacentPlaybackTrack(context, -1));
    Assert::IsTrue(::Stereo2Spatial::CanPlayAdjacentPlaybackTrack(context, 1));
}

TEST_METHOD(PlaybackSummariesReuseCoordinatorState)
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    auto const idleTracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
        MakeTrack(4, L"Neon", false, false),
    };
    auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{
        .playbackCoordinator = &coordinator,
        .projectedTracks = &idleTracks,
        .totalProjectedTrackCount = idleTracks.size(),
        .selectedTrackId = 4,
    };

    Assert::AreEqual(
        L"Selected 'Neon'.",
        ::Stereo2Spatial::BuildPlaybackSessionSummary(context).c_str());
    Assert::AreEqual(
        L"Compare unavailable.",
        ::Stereo2Spatial::BuildPlaybackRouteSummary(context).c_str());

    auto const decision = coordinator.BeginTrackPlayback(
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 4,
            .title = L"Neon",
            .sourcePath = LR"(C:\library\neon.wav)",
            .binauralPath = LR"(C:\outputs\neon_binaural.wav)",
            .canPlaySource = true,
            .canPlayBinaural = true,
            .canPlayComparison = true,
        },
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison,
        true);
    Assert::IsTrue(decision.accepted);

    auto const playingTracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
        MakeTrack(4, L"Neon", false, true),
    };
    context.projectedTracks = &playingTracks;
    context.totalProjectedTrackCount = playingTracks.size();

    Assert::AreEqual(
        L"Now playing 'Neon' as live compare session.",
        ::Stereo2Spatial::BuildPlaybackSessionSummary(context).c_str());
    Assert::AreEqual(
        L"Compare route: left ear = source left, right ear = binaural right.",
        ::Stereo2Spatial::BuildPlaybackRouteSummary(context).c_str());
}

TEST_METHOD(BuildPlaybackSystemMediaUpdateRequestPublishesTrackMetadataAndSeekState)
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    auto const decision = coordinator.BeginTrackPlayback(
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 8,
            .title = L"Pulse",
            .sourcePath = LR"(C:\library\pulse.wav)",
            .canPlaySource = true,
        },
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        true);
    Assert::IsTrue(decision.accepted);
    coordinator.ApplyImmediateSeekPosition(9.5);

    auto const tracks = std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
        MakeTrack(8, L"Pulse", false, false),
        MakeTrack(9, L"Signal", false, false),
    };
    auto context = ::Stereo2Spatial::ShellPlaybackPresentationContext{};
    context.playbackCoordinator = &coordinator;
    context.projectedTracks = &tracks;
    context.totalProjectedTrackCount = tracks.size();
    context.selectedTrackId = 8;

    auto const request = ::Stereo2Spatial::BuildPlaybackSystemMediaUpdateRequest(context);
    Assert::IsTrue(request.hasSelectedTrack);
    Assert::IsTrue(request.selectedTrack.has_value());
    Assert::AreEqual(L"Pulse", request.selectedTrack->title.c_str());
    Assert::AreEqual(L"Artist", request.selectedTrack->artist.c_str());
    Assert::AreEqual(L"Album", request.selectedTrack->albumTitle.c_str());
    Assert::AreEqual(9.5, request.seekPositionSeconds, 0.001);
    Assert::IsTrue(request.canPlayNext);
    Assert::IsFalse(request.canPlayPrevious);
    Assert::AreEqual(L"Pulse", request.playbackState.nowPlayingTitle.c_str());
}
}
;
}
