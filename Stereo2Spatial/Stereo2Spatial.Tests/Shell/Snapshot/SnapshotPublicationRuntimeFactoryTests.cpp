#include "Shell/Snapshot/SnapshotPublicationRuntimeFactory.h"

#include "Shell/Catalog/Models/HistoryJobItem.h"
#include "Shell/Catalog/Models/LibraryQueueItem.h"
#include "Shell/Catalog/Models/LibraryRootItem.h"
#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Catalog/CatalogCollectionPresenter.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
template <typename TItem>
winrt::Windows::Foundation::Collections::IObservableVector<TItem> MakeObservableVector()
{
    return winrt::single_threaded_observable_vector<TItem>();
}

struct SnapshotPublicationRuntimeHarness
{
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState operationState;
    ::Stereo2Spatial::ShellSnapshotState snapshotState;
    ::Stereo2Spatial::ShellCatalogCollectionPresenterState presenterState;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryRootItem> libraryRoots = MakeObservableVector<winrt::Stereo2Spatial::LibraryRootItem>();
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> libraryTracks = MakeObservableVector<winrt::Stereo2Spatial::LibraryTrackItem>();
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> libraryQueue = MakeObservableVector<winrt::Stereo2Spatial::LibraryQueueItem>();
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::HistoryJobItem> historyJobs = MakeObservableVector<winrt::Stereo2Spatial::HistoryJobItem>();
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ModelInventoryItem> modelInventory = MakeObservableVector<winrt::Stereo2Spatial::ModelInventoryItem>();
    int64_t selectedLibraryTrackId = 0;
    std::vector<int64_t> selectedLibraryTrackIds;
    int64_t nowPlayingTrackId = 0;
    int restoreSelectionsCallCount = 0;
    int raiseSnapshotPropertyChangesCount = 0;
    int raiseProjectionPropertyChangesCount = 0;
    int maybeLoadMoreLibraryTracksCount = 0;
    int maybeLoadMoreHistoryJobsCount = 0;
    std::vector<int64_t> updatedVisibleTrackIds;
    std::vector<std::wstring> raisedPropertyNames;

    [[nodiscard]] ::Stereo2Spatial::ShellCatalogCollectionPresenterContext BuildPresenterContext()
    {
        return ::Stereo2Spatial::ShellCatalogCollectionPresenterContext{
            .state = presenterState,
            .libraryRoots = libraryRoots,
            .libraryTracks = libraryTracks,
            .libraryQueue = libraryQueue,
            .historyJobs = historyJobs,
            .modelInventory = modelInventory,
            .selectedLibraryTrackId =
                [this]()
            {
                return selectedLibraryTrackId;
            },
            .selectedLibraryTrackIds =
                [this]()
            {
                return selectedLibraryTrackIds;
            },
            .nowPlayingTrackId =
                [this]()
            {
                return nowPlayingTrackId;
            },
            .notifyVisibleLibraryTrackUpdated =
                [this](int64_t const trackId)
            {
                updatedVisibleTrackIds.push_back(trackId);
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotPublicationRuntimeServices BuildServices(
        uint32_t const initialLibraryTrackCount = 120,
        uint32_t const initialHistoryJobCount = 120)
    {
        return ::Stereo2Spatial::ShellSnapshotPublicationRuntimeServices{
            .operationState = operationState,
            .snapshotState = snapshotState,
            .initialLibraryTrackCount = initialLibraryTrackCount,
            .initialHistoryJobCount = initialHistoryJobCount,
            .dispatcher = nullptr,
            .buildCatalogCollectionPresenterContext =
                [this]()
            {
                return BuildPresenterContext();
            },
            .restoreSelectionsFromSnapshot =
                [this]()
            {
                ++restoreSelectionsCallCount;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyNames.emplace_back(propertyName);
            },
            .raiseSnapshotPropertyChanges =
                [this]()
            {
                ++raiseSnapshotPropertyChangesCount;
            },
            .raiseProjectionPropertyChanges =
                [this]()
            {
                ++raiseProjectionPropertyChangesCount;
            },
            .raiseLibraryPropertyChanges =
                []() {},
            .raisePlaybackPropertyChanges =
                []() {},
            .raiseGenerationPropertyChanges =
                []() {},
            .maybeLoadMoreLibraryTracks =
                [this]()
            {
                ++maybeLoadMoreLibraryTracksCount;
            },
            .maybeLoadMoreHistoryJobs =
                [this]()
            {
                ++maybeLoadMoreHistoryJobsCount;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotPublicationRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSnapshotPublicationCommandContextReconcilesProjectedCollectionsWithConfiguredPageSizes)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSnapshotPublicationCommandContextSchedulesContinuationCallbacks)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(TryApplyVisibleLibraryTrackSnapshotNotifiesPresenterContext)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(TryApplyVisibleLibraryTrackSnapshotDoesNotNotifyForNoOpUpdate)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(TryApplyVisibleLibraryTrackSnapshotRequiresRefreshForImmutableMetadataDrift)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ReconcileLibraryTracksCollectionReplacesVisibleTrackWhenImmutableMetadataChanges)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                TEST_METHOD(BuildShellSnapshotPublicationCommandContextReconcilesProjectedCollectionsWithConfiguredPageSizes){
                                                                                    SnapshotPublicationRuntimeHarness harness;
::Stereo2Spatial::ShellDataSnapshot snapshot;
::Stereo2Spatial::ShellViewProjectedSnapshot projectedSnapshot;
projectedSnapshot.libraryRoots.push_back({
    .title = L"Music",
    .summary = L"1 root",
    .pathText = L"E:\\music",
});
projectedSnapshot.libraryQueue.push_back({
    .queueJobId = 4,
    .title = L"Atlas",
    .summary = L"Queued",
    .status = L"Pending",
    .pathText = L"E:\\music\\atlas.wav",
    .canPrioritize = true,
});
projectedSnapshot.historyJobs.push_back({
    .jobId = 7,
    .title = L"Atlas",
    .summary = L"Done",
    .status = L"Completed",
    .pathText = L"E:\\outputs\\atlas",
    .artifactSummary = L"7.1.4",
});
projectedSnapshot.modelInventory.push_back({
    .title = L"Recommended",
    .summary = L"Ready",
    .status = L"Ready",
    .pathText = L"E:\\models\\recommended",
    .contractSummary = L"Ready",
    .hasCapabilities = true,
    .architecture = s2s::model::SpatialModelArchitecture::Waveform,
    .outputMode = s2s::model::SpatialOutputMode::DirectBinaural,
    .targetChannels = 2,
    .mixStyleDim = 10,
    .sampleRate = 24000,
    .channelLayout = L"binaural",
});
for (int64_t trackId = 1; trackId <= 4; ++trackId)
{
    ::Stereo2Spatial::LibraryTrackSnapshot trackSnapshot;
    trackSnapshot.trackId = trackId;
    trackSnapshot.title = L"Track " + std::to_wstring(trackId);
    trackSnapshot.browseSummary = L"Artist | Album";
    trackSnapshot.summary = L"48 kHz";
    trackSnapshot.status = L"Ready";
    trackSnapshot.badgeText = L"Ready";
    trackSnapshot.pathText = L"E:\\music\\track.wav";
    trackSnapshot.artist = L"Artist";
    trackSnapshot.albumTitle = L"Album";
    trackSnapshot.queueActionLabel = L"Queue";
    trackSnapshot.canQueueGeneration = true;
    projectedSnapshot.libraryTracks.push_back(std::move(trackSnapshot));
}

harness.snapshotState.ApplyLoadedSnapshot(
    std::move(snapshot),
    std::move(projectedSnapshot));

auto const context = ::Stereo2Spatial::BuildShellSnapshotPublicationCommandContext(
    harness.BuildServices(2, 3));
::Stereo2Spatial::ExecutePublishSnapshotCommand(context, true);

Assert::AreEqual(uint32_t{1}, harness.libraryRoots.Size());
Assert::AreEqual(uint32_t{2}, harness.libraryTracks.Size());
Assert::AreEqual(uint32_t{1}, harness.libraryQueue.Size());
Assert::AreEqual(uint32_t{1}, harness.historyJobs.Size());
Assert::AreEqual(uint32_t{1}, harness.modelInventory.Size());
auto const projectedModel = harness.modelInventory.GetAt(0);
Assert::AreEqual(
    L"V2 \u00b7 Waveform \u00b7 Direct binaural \u00b7 Mix-style controls available",
    projectedModel.CapabilitySummary().c_str());
Assert::IsTrue(
    projectedModel.Architecture() ==
    winrt::Stereo2Spatial::ModelArchitecture::Waveform);
Assert::IsTrue(
    projectedModel.OutputMode() ==
    winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural);
Assert::AreEqual(2, projectedModel.TargetChannels());
Assert::AreEqual(10, projectedModel.MixStyleDim());
Assert::IsTrue(projectedModel.SupportsMixStyleConditioning());
Assert::IsFalse(projectedModel.UsesHrtf());
Assert::AreEqual(uint32_t{2}, harness.presenterState.visibleLibraryTrackCount);
Assert::AreEqual(uint32_t{1}, harness.presenterState.visibleHistoryJobCount);
Assert::AreEqual(1, harness.restoreSelectionsCallCount);
Assert::AreEqual(1, harness.raiseSnapshotPropertyChangesCount);
Assert::IsFalse(harness.operationState.applyingSnapshot);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellSnapshotPublicationCommandContextSchedulesContinuationCallbacks)
{
    SnapshotPublicationRuntimeHarness harness;
    auto const context = ::Stereo2Spatial::BuildShellSnapshotPublicationCommandContext(
        harness.BuildServices());

    ::Stereo2Spatial::ExecuteApplySnapshotPublicationPlan(
        context,
        {
            .scheduleLibraryTrackContinuation = true,
            .scheduleHistoryContinuation = true,
        });

    Assert::AreEqual(1, harness.maybeLoadMoreLibraryTracksCount);
    Assert::AreEqual(1, harness.maybeLoadMoreHistoryJobsCount);
}

TEST_METHOD(TryApplyVisibleLibraryTrackSnapshotNotifiesPresenterContext)
{
    SnapshotPublicationRuntimeHarness harness;
    harness.selectedLibraryTrackId = 7;
    harness.selectedLibraryTrackIds = {7, 9};

    harness.libraryTracks.Append(
        winrt::make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
            7,
            L"Atlas",
            L"Artist | Album",
            L"48 kHz | 24-bit | 2 ch",
            L"Ready",
            L"Ready",
            LR"(E:\music\atlas.wav)",
            L"",
            L"",
            L"Queue",
            L"Artist",
            L"Album",
            false,
            false,
            true));

    auto const result = ::Stereo2Spatial::TryApplyVisibleLibraryTrackSnapshot(
        harness.BuildPresenterContext(),
        7,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas",
            .browseSummary = L"Artist | Album",
            .summary = L"Queued",
            .status = L"Running",
            .badgeText = L"Working",
            .pathText = LR"(E:\music\atlas.wav)",
            .artist = L"Artist",
            .albumTitle = L"Album",
            .queueActionLabel = L"Queued",
            .canQueueGeneration = false,
        });

    Assert::IsTrue(
        result == ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::UpdatedInPlace);
    Assert::AreEqual(size_t{1}, harness.updatedVisibleTrackIds.size());
    Assert::AreEqual(int64_t{7}, harness.updatedVisibleTrackIds.front());
    auto const item = harness.libraryTracks.GetAt(0);
    Assert::AreEqual(L"Running", std::wstring(item.Status()).c_str());
    Assert::AreEqual(L"Working", std::wstring(item.BadgeText()).c_str());
}

TEST_METHOD(TryApplyVisibleLibraryTrackSnapshotDoesNotNotifyForNoOpUpdate)
{
    SnapshotPublicationRuntimeHarness harness;
    harness.selectedLibraryTrackId = 7;
    harness.selectedLibraryTrackIds = {7};

    harness.libraryTracks.Append(
        winrt::make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
            7,
            L"Atlas",
            L"Artist | Album",
            L"Queued",
            L"Running",
            L"Working",
            LR"(E:\music\atlas.wav)",
            L"",
            L"",
            L"Queued",
            L"Artist",
            L"Album",
            false,
            false,
            false));

    auto const result = ::Stereo2Spatial::TryApplyVisibleLibraryTrackSnapshot(
        harness.BuildPresenterContext(),
        7,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas",
            .browseSummary = L"Artist | Album",
            .summary = L"Queued",
            .status = L"Running",
            .badgeText = L"Working",
            .pathText = LR"(E:\music\atlas.wav)",
            .artist = L"Artist",
            .albumTitle = L"Album",
            .queueActionLabel = L"Queued",
            .canQueueGeneration = false,
        });

    Assert::IsTrue(
        result == ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::UpdatedInPlace);
    Assert::IsTrue(harness.updatedVisibleTrackIds.empty());
}

TEST_METHOD(TryApplyVisibleLibraryTrackSnapshotRequiresRefreshForImmutableMetadataDrift)
{
    SnapshotPublicationRuntimeHarness harness;
    harness.selectedLibraryTrackId = 7;
    harness.selectedLibraryTrackIds = {7};

    harness.libraryTracks.Append(
        winrt::make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
            7,
            L"Atlas",
            L"Artist | Album",
            L"Queued",
            L"Running",
            L"Working",
            LR"(E:\music\atlas.wav)",
            L"",
            L"",
            L"Queued",
            L"Artist",
            L"Album",
            false,
            false,
            false));

    auto const result = ::Stereo2Spatial::TryApplyVisibleLibraryTrackSnapshot(
        harness.BuildPresenterContext(),
        7,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas (Retagged)",
            .browseSummary = L"Updated Artist | Updated Album",
            .summary = L"Queued",
            .status = L"Running",
            .badgeText = L"Working",
            .pathText = LR"(E:\music\atlas.wav)",
            .artist = L"Updated Artist",
            .albumTitle = L"Updated Album",
            .queueActionLabel = L"Queued",
            .canQueueGeneration = false,
        });

    Assert::IsTrue(
        result == ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::RequiresRefresh);
    Assert::IsTrue(harness.updatedVisibleTrackIds.empty());
    auto const item = harness.libraryTracks.GetAt(0);
    Assert::AreEqual(L"Atlas", std::wstring(item.Title()).c_str());
}

TEST_METHOD(ReconcileLibraryTracksCollectionReplacesVisibleTrackWhenImmutableMetadataChanges)
{
    SnapshotPublicationRuntimeHarness harness;
    harness.selectedLibraryTrackId = 7;
    harness.selectedLibraryTrackIds = {7};

    harness.libraryTracks.Append(
        winrt::make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
            7,
            L"Atlas",
            L"Artist | Album",
            L"Queued",
            L"Running",
            L"Working",
            LR"(E:\music\atlas.wav)",
            L"",
            L"",
            L"Queued",
            L"Artist",
            L"Album",
            false,
            false,
            false));

    auto const originalItem = harness.libraryTracks.GetAt(0);

    ::Stereo2Spatial::ReconcileLibraryTracksCollection(
        harness.BuildPresenterContext(),
        {
            ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 7,
                .title = L"Atlas (Retagged)",
                .browseSummary = L"Updated Artist | Updated Album",
                .summary = L"Queued",
                .status = L"Running",
                .badgeText = L"Working",
                .pathText = LR"(E:\music\atlas.wav)",
                .artist = L"Updated Artist",
                .albumTitle = L"Updated Album",
                .queueActionLabel = L"Queued",
                .canQueueGeneration = false,
            },
        },
        1);

    auto const updatedItem = harness.libraryTracks.GetAt(0);
    Assert::IsFalse(updatedItem == originalItem);
    Assert::AreEqual(L"Atlas (Retagged)", std::wstring(updatedItem.Title()).c_str());
    Assert::AreEqual(L"Updated Artist | Updated Album", std::wstring(updatedItem.BrowseSummary()).c_str());
    Assert::AreEqual(L"Updated Artist", std::wstring(updatedItem.Artist()).c_str());
    Assert::AreEqual(L"Updated Album", std::wstring(updatedItem.AlbumTitle()).c_str());
    Assert::AreEqual(L"Running", std::wstring(updatedItem.Status()).c_str());
}
}
;
}
