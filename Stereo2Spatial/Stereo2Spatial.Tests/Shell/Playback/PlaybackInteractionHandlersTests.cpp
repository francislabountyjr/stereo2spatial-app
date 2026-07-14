#include "Shell/Playback/PlaybackInteractionHandlers.h"

#include <CppUnitTest.h>

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct PlaybackInteractionHarness
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    ::Stereo2Spatial::ShellPlaybackWorkflow workflow;
    std::unordered_map<int64_t, ::Stereo2Spatial::ShellPlaybackTrack> tracks;
    std::vector<int64_t> projectedTrackIds{7, 9};
    int64_t selectedTrackId = 7;
    int64_t synchronizedTrackId = 0;
    int resolvedTrackCount = 0;
    int raisePlaybackPropertyChangesCount = 0;
    int stopSeekTimerCount = 0;
    int restartSeekTimerCount = 0;
    int swapRouteCount = 0;
    double appliedPlaybackVolume = -1.0;
    double appliedComparisonLeftVolume = -1.0;
    double appliedComparisonRightVolume = -1.0;
    std::wstring actionSummary;

    PlaybackInteractionHarness()
    {
        tracks.emplace(
            7,
            ::Stereo2Spatial::ShellPlaybackTrack{
                .trackId = 7,
                .title = L"Pulse",
                .sourcePath = LR"(C:\library\pulse.wav)",
                .spatialPath = LR"(C:\outputs\pulse_spatial.wav)",
                .binauralPath = LR"(C:\outputs\pulse_binaural.wav)",
                .canPlaySource = true,
                .canPlaySpatial = true,
                .canPlayBinaural = true,
                .canPlayComparison = true,
            });
        tracks.emplace(
            9,
            ::Stereo2Spatial::ShellPlaybackTrack{
                .trackId = 9,
                .title = L"Atlas",
                .sourcePath = LR"(C:\library\atlas.wav)",
                .spatialPath = LR"(C:\outputs\atlas_spatial.wav)",
                .binauralPath = LR"(C:\outputs\atlas_binaural.wav)",
                .canPlaySource = true,
                .canPlaySpatial = true,
                .canPlayBinaural = true,
                .canPlayComparison = true,
            });
    }

    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellPlaybackInteractionContext{
            .buildPlaybackSessionCommandContext =
                [this]()
            {
                ::Stereo2Spatial::ShellPlaybackSessionCommandContext context;
                context.playbackCoordinator = &coordinator;
                context.playbackWorkflow = &workflow;
                context.simulatePlayback = true;
                context.playbackRuntime =
                    [this]()
                {
                    return ::Stereo2Spatial::ShellPlaybackRuntime{
                        .nativeComparisonPlaybackActive =
                            []()
                        {
                            return true;
                        },
                        .swapNativeComparisonSides =
                            [this]()
                        {
                            ++swapRouteCount;
                        },
                    };
                };
                context.resolvePlaybackTrack =
                    [this](int64_t const trackId) -> std::optional<::Stereo2Spatial::ShellPlaybackTrack>
                {
                    ++resolvedTrackCount;
                    if (auto const iterator = tracks.find(trackId); iterator != tracks.end())
                    {
                        return iterator->second;
                    }

                    return std::nullopt;
                };
                context.selectedTrackId =
                    [this]()
                {
                    return selectedTrackId;
                };
                context.projectedTrackIndex =
                    [this](int64_t const trackId) -> std::optional<size_t>
                {
                    for (size_t index = 0; index < projectedTrackIds.size(); ++index)
                    {
                        if (projectedTrackIds[index] == trackId)
                        {
                            return index;
                        }
                    }

                    return std::nullopt;
                };
                context.projectedTrackIdAt =
                    [this](size_t const index) -> std::optional<int64_t>
                {
                    if (index >= projectedTrackIds.size())
                    {
                        return std::nullopt;
                    }

                    return projectedTrackIds[index];
                };
                context.loadedProjectedTrackCount =
                    [this]()
                {
                    return projectedTrackIds.size();
                };
                context.totalProjectedTrackCount =
                    [this]()
                {
                    return projectedTrackIds.size();
                };
                context.synchronizeSelectedTrack =
                    [this](int64_t const trackId)
                {
                    synchronizedTrackId = trackId;
                    selectedTrackId = trackId;
                };
                context.ensureVisibleTrackCount =
                    [](uint32_t) {};
                context.stopPlaybackSeekTimer =
                    [this]()
                {
                    ++stopSeekTimerCount;
                };
                context.restartPlaybackSeekTimer =
                    [this]()
                {
                    ++restartSeekTimerCount;
                };
                context.raisePlaybackPropertyChanges =
                    [this]()
                {
                    ++raisePlaybackPropertyChangesCount;
                };
                context.raisePropertyChanged =
                    [](std::wstring_view) {};
                context.updateActionSummary =
                    [this](winrt::hstring const& summary)
                {
                    actionSummary = summary.c_str();
                };
                context.applyPlaybackVolume =
                    [this](double const value)
                {
                    appliedPlaybackVolume = value;
                };
                context.applyComparisonChannelVolumes =
                    [this](double const leftVolume, double const rightVolume)
                {
                    appliedComparisonLeftVolume = leftVolume;
                    appliedComparisonRightVolume = rightVolume;
                };
                context.persistPlaybackVolumePercent =
                    [](double) {};
                context.persistComparisonLeftVolumePercent =
                    [](double) {};
                context.persistComparisonRightVolumePercent =
                    [](double) {};
                return context;
            },
            .updateActionSummary =
                [this](winrt::hstring const& summary)
            {
                actionSummary = summary.c_str();
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteStartTrackPlaybackInteractionRequiresResolvedTrackId)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteStartSelectedPlaybackInteractionStartsSelectedTrack)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackInteractionsMutatePlaybackStateThroughSessionCommands)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ExecuteStartTrackPlaybackInteractionRequiresResolvedTrackId){
                                                PlaybackInteractionHarness harness;
::Stereo2Spatial::ExecuteStartTrackPlaybackInteraction(
    harness.BuildContext(),
    0,
    ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison);

Assert::AreEqual(
    L"The selected library track could not be resolved for compare playback.",
    harness.actionSummary.c_str());
Assert::AreEqual(0, harness.resolvedTrackCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteStartSelectedPlaybackInteractionStartsSelectedTrack)
{
    PlaybackInteractionHarness harness;
    ::Stereo2Spatial::ExecuteStartSelectedPlaybackInteraction(
        harness.BuildContext(),
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Binaural);

    Assert::AreEqual(1, harness.resolvedTrackCount);
    Assert::AreEqual(int64_t{7}, harness.coordinator.State().nowPlayingTrackId);
    Assert::AreEqual(L"Pulse", harness.coordinator.State().nowPlayingTitle.c_str());
    Assert::AreEqual(L"binaural", harness.coordinator.State().nowPlayingKind.c_str());
    Assert::AreEqual(
        L"Starting binaural output playback for 'Pulse'.",
        harness.actionSummary.c_str());
    Assert::IsTrue(harness.raisePlaybackPropertyChangesCount > 0);
}

TEST_METHOD(PlaybackInteractionsMutatePlaybackStateThroughSessionCommands)
{
    PlaybackInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteStartTrackPlaybackInteraction(
        context,
        9,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison);
    Assert::AreEqual(int64_t{9}, harness.coordinator.State().nowPlayingTrackId);
    Assert::AreEqual(int64_t{9}, harness.synchronizedTrackId);
    Assert::AreEqual(
        L"Starting live compare session playback for 'Atlas'.",
        harness.actionSummary.c_str());

    ::Stereo2Spatial::ExecuteSwapPlaybackComparisonRouteInteraction(context);
    Assert::AreEqual(1, harness.swapRouteCount);
    Assert::AreEqual(
        L"Swapped the compare channels.",
        harness.actionSummary.c_str());

    ::Stereo2Spatial::ExecutePausePlaybackInteraction(context);
    Assert::AreEqual(L"paused", harness.coordinator.State().transportState.c_str());

    ::Stereo2Spatial::ExecuteResumePlaybackInteraction(context);
    Assert::AreEqual(L"playing", harness.coordinator.State().transportState.c_str());

    ::Stereo2Spatial::ExecutePlaybackSeekInteraction(context, 11.5);
    Assert::IsTrue(harness.coordinator.State().seekPending);
    Assert::AreEqual(11.5, harness.coordinator.State().SeekPositionSeconds(), 0.001);
    Assert::AreEqual(1, harness.restartSeekTimerCount);

    auto const propertyRefreshCountBeforeVolumeChanges =
        harness.raisePlaybackPropertyChangesCount;
    ::Stereo2Spatial::ExecutePlaybackVolumeInteraction(context, 42.0);
    ::Stereo2Spatial::ExecuteComparisonLeftVolumeInteraction(context, 25.0);
    ::Stereo2Spatial::ExecuteComparisonRightVolumeInteraction(context, 75.0);
    Assert::AreEqual(
        propertyRefreshCountBeforeVolumeChanges + 3,
        harness.raisePlaybackPropertyChangesCount);
    Assert::AreEqual(0.42, harness.appliedPlaybackVolume, 0.001);
    Assert::AreEqual(0.25, harness.appliedComparisonLeftVolume, 0.001);
    Assert::AreEqual(0.75, harness.appliedComparisonRightVolume, 0.001);
    Assert::AreEqual(42.0, harness.coordinator.State().volumePercent, 0.001);
    Assert::AreEqual(25.0, harness.coordinator.State().comparisonLeftVolumePercent, 0.001);
    Assert::AreEqual(75.0, harness.coordinator.State().comparisonRightVolumePercent, 0.001);

    ::Stereo2Spatial::ExecuteAdjacentTrackPlaybackInteraction(context, -1);
    Assert::AreEqual(int64_t{7}, harness.coordinator.State().nowPlayingTrackId);
    Assert::AreEqual(int64_t{7}, harness.synchronizedTrackId);

    ::Stereo2Spatial::ExecuteStopPlaybackInteraction(context);
    Assert::IsFalse(harness.coordinator.State().busy);
    Assert::AreEqual(4, harness.stopSeekTimerCount);
}
}
;
}
