#include "Shell/Playback/PlaybackSeekTimerHandlers.h"

#include <CppUnitTest.h>

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct PlaybackSeekTimerHarness
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    ::Stereo2Spatial::ShellPlaybackWorkflow workflow;
    std::unordered_map<int64_t, ::Stereo2Spatial::ShellPlaybackTrack> tracks;
    std::vector<int64_t> projectedTrackIds{7};
    int stopTimerCount = 0;
    int restartTimerCount = 0;
    int timerContextBuildCount = 0;
    double managedSeekSeconds = -1.0;

    PlaybackSeekTimerHarness()
    {
        tracks.emplace(
            7,
            ::Stereo2Spatial::ShellPlaybackTrack{
                .trackId = 7,
                .title = L"Pulse",
                .sourcePath = LR"(C:\library\pulse.wav)",
                .canPlaySource = true,
            });
    }

    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackSessionCommandContext BuildSessionCommandContext()
    {
        ::Stereo2Spatial::ShellPlaybackSessionCommandContext context;
        context.playbackCoordinator = &coordinator;
        context.playbackWorkflow = &workflow;
        context.simulatePlayback = true;
        context.playbackRuntime =
            [this]()
        {
            return ::Stereo2Spatial::ShellPlaybackRuntime{
                .seekManaged =
                    [this](double const positionSeconds)
                {
                    managedSeekSeconds = positionSeconds;
                },
            };
        };
        context.resolvePlaybackTrack =
            [this](int64_t const trackId) -> std::optional<::Stereo2Spatial::ShellPlaybackTrack>
        {
            if (auto const iterator = tracks.find(trackId); iterator != tracks.end())
            {
                return iterator->second;
            }

            return std::nullopt;
        };
        context.selectedTrackId =
            []()
        {
            return int64_t{7};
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
        context.stopPlaybackSeekTimer =
            [this]()
        {
            ++stopTimerCount;
        };
        context.restartPlaybackSeekTimer =
            [this]()
        {
            ++restartTimerCount;
        };
        context.raisePlaybackPropertyChanges =
            []() {};
        context.raisePropertyChanged =
            [](std::wstring_view) {};
        context.updateActionSummary =
            [](winrt::hstring const&) {};
        context.applyPlaybackVolume =
            [](double) {};
        context.applyComparisonChannelVolumes =
            [](double, double) {};
        context.persistPlaybackVolumePercent =
            [](double) {};
        context.persistComparisonLeftVolumePercent =
            [](double) {};
        context.persistComparisonRightVolumePercent =
            [](double) {};
        return context;
    }

    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackSeekTimerContext BuildTimerContext()
    {
        return ::Stereo2Spatial::ShellPlaybackSeekTimerContext{
            .stopTimer =
                [this]()
            {
                ++stopTimerCount;
                return true;
            },
            .restartTimer =
                [this]()
            {
                ++restartTimerCount;
                return true;
            },
            .buildPlaybackSessionCommandContext =
                [this]()
            {
                ++timerContextBuildCount;
                return BuildSessionCommandContext();
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackSeekTimerHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackSeekTimerInteractionsControlTimerState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SubmitPendingPlaybackSeekTimerInteractionBuildsContextAndSubmitsSeek)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(PlaybackSeekTimerInteractionsControlTimerState){
                                    PlaybackSeekTimerHarness harness;
auto const context = harness.BuildTimerContext();

::Stereo2Spatial::ExecuteStopPlaybackSeekTimerInteraction(context);
::Stereo2Spatial::ExecuteRestartPlaybackSeekTimerInteraction(context);

Assert::AreEqual(1, harness.stopTimerCount);
Assert::AreEqual(1, harness.restartTimerCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SubmitPendingPlaybackSeekTimerInteractionBuildsContextAndSubmitsSeek)
{
    PlaybackSeekTimerHarness harness;
    auto const sessionContext = harness.BuildSessionCommandContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        sessionContext,
        7,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        false);
    ::Stereo2Spatial::ExecuteQueuePlaybackSeekCommand(sessionContext, 3.5);

    ::Stereo2Spatial::ExecuteSubmitPendingPlaybackSeekTimerInteraction(
        harness.BuildTimerContext());

    Assert::AreEqual(1, harness.timerContextBuildCount);
    Assert::AreEqual(1, harness.restartTimerCount);
    Assert::AreEqual(3.5, harness.managedSeekSeconds, 0.001);
    Assert::IsFalse(harness.coordinator.State().seekPending);
}
}
;
}
