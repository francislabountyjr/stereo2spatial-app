#include "Shell/Playback/PlaybackSessionCommands.h"

#include <CppUnitTest.h>

#include <exception>
#include <functional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;
using namespace Windows::Foundation;

namespace
{
template <typename TFactory>
void RunAsyncAction(TFactory&& factory)
{
    std::exception_ptr failure;
    std::thread worker(
        [&failure, factory = std::forward<TFactory>(factory)]() mutable
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                factory().get();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        });
    worker.join();
    if (failure != nullptr)
    {
        std::rethrow_exception(failure);
    }
}

IAsyncAction ImmediateAsync(std::function<void()> work)
{
    if (work)
    {
        work();
    }

    co_return;
}

struct PlaybackHarness
{
    ::Stereo2Spatial::ShellPlaybackCoordinator coordinator;
    ::Stereo2Spatial::ShellPlaybackWorkflow workflow;
    std::unordered_map<int64_t, ::Stereo2Spatial::ShellPlaybackTrack> tracks;
    std::vector<int64_t> projectedTrackIds;
    size_t totalProjectedTrackCount = 0;
    int64_t selectedTrackId = 0;
    int64_t synchronizedTrackId = 0;
    int continueDirection = 0;
    int64_t continueExpectedTrackId = 0;
    uint32_t continueDesiredCount = 0;
    uint32_t ensuredVisibleCount = 0;
    uint32_t ensuredLoadedCount = 0;
    int raisePlaybackPropertyChangesCount = 0;
    int stopSeekTimerCount = 0;
    int restartSeekTimerCount = 0;
    int nativePlayCount = 0;
    int managedPlayCount = 0;
    int nativeSwapCount = 0;
    double managedSeekSeconds = -1.0;
    double appliedPlaybackVolume = -1.0;
    double appliedComparisonLeftVolume = -1.0;
    double appliedComparisonRightVolume = -1.0;
    std::vector<std::wstring> raisedProperties;
    std::wstring actionSummary;
    bool simulatePlayback = false;
    std::function<void()> ensureTracksLoadedWork;

    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackSessionCommandContext BuildContext()
    {
        ::Stereo2Spatial::ShellPlaybackSessionCommandContext context;
        context.playbackCoordinator = &coordinator;
        context.playbackWorkflow = &workflow;
        context.simulatePlayback = simulatePlayback;
        context.playbackRuntime =
            [this]()
        {
            return ::Stereo2Spatial::ShellPlaybackRuntime{
                .playNative =
                    [this](auto const&, auto const&, auto const&)
                {
                    ++nativePlayCount;
                },
                .playManaged =
                    [this](auto const&, auto const&, auto const&)
                {
                    ++managedPlayCount;
                },
                .seekManaged =
                    [this](double const positionSeconds)
                {
                    managedSeekSeconds = positionSeconds;
                },
                .nativeComparisonPlaybackActive =
                    []()
                {
                    return true;
                },
                .swapNativeComparisonSides =
                    [this]()
                {
                    ++nativeSwapCount;
                },
            };
        };
        context.uiDispatcher =
            [](std::function<void()> work)
        {
            if (work)
            {
                work();
            }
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
            return totalProjectedTrackCount == 0
                       ? projectedTrackIds.size()
                       : totalProjectedTrackCount;
        };
        context.synchronizeSelectedTrack =
            [this](int64_t const trackId)
        {
            synchronizedTrackId = trackId;
            selectedTrackId = trackId;
        };
        context.continueAdjacentTrackPlaybackAsync =
            [this](int const direction, int64_t const expectedTrackId, uint32_t const desiredCount)
        {
            continueDirection = direction;
            continueExpectedTrackId = expectedTrackId;
            continueDesiredCount = desiredCount;
        };
        context.ensureLibraryTracksLoadedAsync =
            [this](uint32_t const desiredCount)
        {
            ensuredLoadedCount = desiredCount;
            return ImmediateAsync(
                [this]()
                {
                    if (ensureTracksLoadedWork)
                    {
                        ensureTracksLoadedWork();
                    }
                });
        };
        context.ensureVisibleTrackCount =
            [this](uint32_t const desiredCount)
        {
            ensuredVisibleCount = desiredCount;
        };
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
            [this](std::wstring_view const propertyName)
        {
            raisedProperties.emplace_back(propertyName);
        };
        context.updateActionSummary =
            [this](hstring const& summary)
        {
            actionSummary = summary.c_str();
        };
        context.applyPlaybackVolume =
            [this](double const volume)
        {
            appliedPlaybackVolume = volume;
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
        context.onPlaybackProgress =
            [this](::Stereo2Spatial::NativePlaybackProgress const& progress)
        {
            ::Stereo2Spatial::ExecuteApplyPlaybackProgressCommand(BuildContext(), progress);
        };
        context.onPlaybackCompletion =
            [this](::Stereo2Spatial::NativePlaybackResult const& result)
        {
            ::Stereo2Spatial::ExecuteApplyPlaybackCompletionCommand(BuildContext(), result);
        };
        context.reportUnexpectedAsyncFailure =
            [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {};
        return context;
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackSessionCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteStartPlaybackForTrackIdCommandStartsPlaybackAndSynchronizesSelection)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecutePauseResumeAndStopPlaybackCommandsUpdateSimulatedState)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueAndSubmitPlaybackSeekCommandsDispatchManagedSeek)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteStartAdjacentTrackPlaybackCommandRequestsContinuationForUnloadedTrack)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteContinueAdjacentTrackPlaybackCommandAsyncLoadsAndStartsFallbackTrack)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteApplyPlaybackProgressCommandPublishesFailureSummary)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(ExecuteStartPlaybackForTrackIdCommandStartsPlaybackAndSynchronizesSelection){
                                                                                    PlaybackHarness harness;
harness.tracks.emplace(
    7,
    ::Stereo2Spatial::ShellPlaybackTrack{
        .trackId = 7,
        .title = L"Atlas",
        .sourcePath = LR"(C:\library\atlas.wav)",
        .canPlaySource = true,
    });
harness.projectedTrackIds = {7};
harness.totalProjectedTrackCount = 1;

::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
    harness.BuildContext(),
    7,
    ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
    true);

Assert::AreEqual(static_cast<int64_t>(7), harness.synchronizedTrackId);
Assert::AreEqual(1, harness.managedPlayCount);
Assert::AreEqual(0, harness.nativePlayCount);
Assert::IsTrue(harness.coordinator.State().busy);
Assert::AreEqual(static_cast<int64_t>(7), harness.coordinator.State().nowPlayingTrackId);
Assert::AreEqual(L"Atlas", harness.coordinator.State().nowPlayingTitle.c_str());
auto const expectedSummary =
    L"Starting " +
    ::Stereo2Spatial::ShellPlaybackCoordinator::PlaybackKindSummary(L"source") +
    L" playback for 'Atlas'.";
Assert::AreEqual(expectedSummary.c_str(), harness.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecutePauseResumeAndStopPlaybackCommandsUpdateSimulatedState)
{
    PlaybackHarness harness;
    harness.simulatePlayback = true;
    harness.tracks.emplace(
        7,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 7,
            .title = L"Neon",
            .sourcePath = LR"(C:\library\neon.wav)",
            .canPlaySource = true,
        });
    harness.projectedTrackIds = {7};

    auto const context = harness.BuildContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        context,
        7,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        false);
    ::Stereo2Spatial::ExecutePausePlaybackCommand(context);
    Assert::AreEqual(L"paused", harness.coordinator.State().transportState.c_str());
    ::Stereo2Spatial::ExecuteResumePlaybackCommand(context);
    Assert::AreEqual(L"playing", harness.coordinator.State().transportState.c_str());
    ::Stereo2Spatial::ExecuteStopPlaybackCommand(context);

    Assert::IsFalse(harness.coordinator.State().busy);
    Assert::AreEqual(L"Playback stopped.", harness.actionSummary.c_str());
    Assert::IsTrue(harness.stopSeekTimerCount >= 2);
}

TEST_METHOD(ExecuteQueueAndSubmitPlaybackSeekCommandsDispatchManagedSeek)
{
    PlaybackHarness harness;
    harness.simulatePlayback = true;
    harness.tracks.emplace(
        7,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 7,
            .title = L"Pulse",
            .sourcePath = LR"(C:\library\pulse.wav)",
            .canPlaySource = true,
        });
    harness.projectedTrackIds = {7};

    auto const context = harness.BuildContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        context,
        7,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        false);

    ::Stereo2Spatial::ExecuteQueuePlaybackSeekCommand(context, 3.5);
    ::Stereo2Spatial::ExecuteSubmitPendingPlaybackSeekCommand(context);

    Assert::AreEqual(1, harness.restartSeekTimerCount);
    Assert::AreEqual(3.5, harness.managedSeekSeconds, 0.001);
    Assert::IsFalse(harness.coordinator.State().seekPending);
}

TEST_METHOD(ExecuteStartAdjacentTrackPlaybackCommandRequestsContinuationForUnloadedTrack)
{
    PlaybackHarness harness;
    harness.simulatePlayback = true;
    harness.tracks.emplace(
        1,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 1,
            .title = L"Atlas",
            .sourcePath = LR"(C:\library\atlas.wav)",
            .canPlaySource = true,
        });
    harness.tracks.emplace(
        2,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 2,
            .title = L"Comet",
            .sourcePath = LR"(C:\library\comet.wav)",
            .canPlaySource = true,
        });
    harness.projectedTrackIds = {1};
    harness.totalProjectedTrackCount = 2;

    auto const context = harness.BuildContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        context,
        1,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        false);
    ::Stereo2Spatial::ExecuteStartAdjacentTrackPlaybackCommand(context, 1);

    Assert::AreEqual(1, harness.continueDirection);
    Assert::AreEqual(static_cast<int64_t>(1), harness.continueExpectedTrackId);
    Assert::AreEqual(static_cast<uint32_t>(2), harness.continueDesiredCount);
}

TEST_METHOD(ExecuteContinueAdjacentTrackPlaybackCommandAsyncLoadsAndStartsFallbackTrack)
{
    PlaybackHarness harness;
    harness.simulatePlayback = true;
    harness.tracks.emplace(
        1,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 1,
            .title = L"Orbit",
            .sourcePath = LR"(C:\library\orbit.wav)",
            .spatialPath = LR"(C:\outputs\orbit_spatial.wav)",
            .canPlaySource = true,
            .canPlaySpatial = true,
        });
    harness.tracks.emplace(
        2,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 2,
            .title = L"Signal",
            .sourcePath = LR"(C:\library\signal.wav)",
            .canPlaySource = true,
        });
    harness.projectedTrackIds = {1};
    harness.totalProjectedTrackCount = 2;
    harness.ensureTracksLoadedWork =
        [&harness]()
    {
        harness.projectedTrackIds = {1, 2};
    };

    auto const context = harness.BuildContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        context,
        1,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Spatial,
        false);

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteContinueAdjacentTrackPlaybackCommandAsync(
                context,
                1,
                1,
                2);
        });

    Assert::AreEqual(static_cast<uint32_t>(2), harness.ensuredLoadedCount);
    Assert::AreEqual(static_cast<uint32_t>(2), harness.ensuredVisibleCount);
    Assert::AreEqual(static_cast<int64_t>(2), harness.synchronizedTrackId);
    Assert::AreEqual(static_cast<int64_t>(2), harness.coordinator.State().nowPlayingTrackId);
    Assert::AreEqual(L"source", harness.coordinator.State().nowPlayingKind.c_str());
}

TEST_METHOD(ExecuteApplyPlaybackProgressCommandPublishesFailureSummary)
{
    PlaybackHarness harness;
    harness.tracks.emplace(
        9,
        ::Stereo2Spatial::ShellPlaybackTrack{
            .trackId = 9,
            .title = L"Faultline",
            .sourcePath = LR"(C:\library\faultline.wav)",
            .canPlaySource = true,
        });
    harness.projectedTrackIds = {9};

    auto const context = harness.BuildContext();
    ::Stereo2Spatial::ExecuteStartPlaybackForTrackIdCommand(
        context,
        9,
        ::Stereo2Spatial::ShellLibraryPlaybackMode::Source,
        false);
    ::Stereo2Spatial::ExecuteApplyPlaybackProgressCommand(
        context,
        ::Stereo2Spatial::NativePlaybackProgress{
            .headline = "Playback Failed",
            .detail = "device lost",
        });

    Assert::IsFalse(harness.coordinator.State().busy);
    Assert::AreEqual(L"Playback failed: device lost", harness.actionSummary.c_str());
}
}
;
}
