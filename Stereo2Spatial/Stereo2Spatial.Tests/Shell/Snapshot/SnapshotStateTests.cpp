#include "Shell/Snapshot/SnapshotState.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotStateTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ApplyLoadedSnapshotAndPagedUpdatesPreserveStateContracts)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(UpdateLibraryQueueItemStateKeepsIncrementalProjectionWhenSearchMembershipStaysStable)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ConvertHistoryEntriesPreserveChronologicalInputAndProjectedCountsStayDeterministic)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ProjectedTrackUpdatesHonorPolicyAndSignalSearchMembershipChanges)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(ApplyLoadedSnapshotAndPagedUpdatesPreserveStateContracts){
                                                            ShellSnapshotState state;

ShellDataSnapshot snapshot;
snapshot.libraryTrackTotalCount = 4;
snapshot.libraryTracksFullyLoaded = false;
snapshot.libraryTracks.push_back(LibraryTrackSnapshot{.trackId = 1, .title = L"Alpha Track"});
snapshot.historyJobTotalCount = 4;
snapshot.historyJobsFullyLoaded = false;
snapshot.historyJobs.push_back(HistoryJobSnapshot{.title = L"alpha-history", .pathText = L"C:\\outputs\\alpha"});

ShellViewProjectedSnapshot projected;
projected.libraryTracks = snapshot.libraryTracks;
projected.historyJobs = snapshot.historyJobs;

state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

Assert::IsTrue(state.HasLoadedSnapshot());
Assert::AreEqual(static_cast<uint64_t>(1), state.Version());
Assert::AreEqual(1, static_cast<int>(state.LatestSnapshot().libraryTracks.size()));
Assert::AreEqual(1, static_cast<int>(state.ProjectedSnapshot().historyJobs.size()));

std::vector<LibraryTrackSnapshot> loadedTracks;
loadedTracks.push_back(LibraryTrackSnapshot{.trackId = 2, .title = L"Beta Track"});
state.AppendLibraryTrackPage(std::move(loadedTracks), 4);

Assert::AreEqual(static_cast<uint64_t>(2), state.Version());
Assert::AreEqual(2, static_cast<int>(state.LatestSnapshot().libraryTracks.size()));
Assert::IsFalse(state.LatestSnapshot().libraryTracksFullyLoaded);

std::vector<HistoryJobSnapshot> loadedHistory;
loadedHistory.push_back(HistoryJobSnapshot{.title = L"beta-history", .pathText = L"C:\\outputs\\beta"});
state.AppendHistoryJobPage(std::move(loadedHistory), 2);

Assert::AreEqual(static_cast<uint64_t>(3), state.Version());
Assert::AreEqual(2, static_cast<int>(state.LatestSnapshot().historyJobs.size()));
Assert::IsTrue(state.LatestSnapshot().historyJobsFullyLoaded);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(UpdateLibraryQueueItemStateKeepsIncrementalProjectionWhenSearchMembershipStaysStable)
{
    ShellSnapshotState state;

    ShellDataSnapshot snapshot;
    snapshot.libraryQueue.push_back(LibraryQueueSnapshot{
        .queueJobId = 42,
        .title = L"Alpha Track",
        .summary = L"Queued for generation.",
        .status = L"Queued",
        .canPrioritize = true,
        .canCancel = true,
    });
    snapshot.libraryQueue.push_back(LibraryQueueSnapshot{
        .queueJobId = 99,
        .title = L"Beta Track",
        .summary = L"Queued for generation.",
        .status = L"Queued",
    });

    ShellViewProjectedSnapshot projected;
    projected.libraryQueue = BuildProjectedLibraryQueue(snapshot.libraryQueue, L"alpha");
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    auto const visibleUpdateResult = state.UpdateLibraryQueueItemState(
        42,
        L"Running native generation.",
        L"Generating",
        false,
        true,
        false,
        false,
        L"alpha");

    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::UpdatedInPlace),
        static_cast<int>(visibleUpdateResult));
    Assert::AreEqual(L"Running native generation.", state.LatestSnapshot().libraryQueue.front().summary.c_str());
    Assert::AreEqual(L"Generating", state.ProjectedSnapshot().libraryQueue.front().status.c_str());

    auto const versionAfterProjectedMirror = state.Version();
    auto const hiddenUpdateResult =
        state.UpdateLibraryQueueItemSummary(99, L"Background worker heartbeat.", L"alpha");

    Assert::AreEqual(
        L"Background worker heartbeat.",
        state.LatestSnapshot().libraryQueue.back().summary.c_str());
    Assert::AreEqual(
        L"Running native generation.",
        state.ProjectedSnapshot().libraryQueue.front().summary.c_str());
    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::NoVisibleChange),
        static_cast<int>(hiddenUpdateResult));
    Assert::AreEqual(versionAfterProjectedMirror + 1, state.Version());

    ShellSnapshotState membershipChangeState;
    ShellDataSnapshot membershipChangeSnapshot;
    membershipChangeSnapshot.libraryQueue.push_back(LibraryQueueSnapshot{
        .queueJobId = 7,
        .title = L"Atlas",
        .summary = L"Queued for generation.",
        .status = L"Queued",
    });
    ShellViewProjectedSnapshot membershipChangeProjected;
    membershipChangeProjected.libraryQueue = BuildProjectedLibraryQueue(
        membershipChangeSnapshot.libraryQueue,
        L"queued");
    membershipChangeState.ApplyLoadedSnapshot(
        std::move(membershipChangeSnapshot),
        std::move(membershipChangeProjected));

    auto const refreshRequiredResult = membershipChangeState.UpdateLibraryQueueItemState(
        7,
        L"Running native generation.",
        L"Generating",
        false,
        true,
        false,
        false,
        L"queued");

    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::RequiresRefresh),
        static_cast<int>(refreshRequiredResult));
    Assert::AreEqual(
        L"Queued",
        membershipChangeState.ProjectedSnapshot().libraryQueue.front().status.c_str());
}

TEST_METHOD(ConvertHistoryEntriesPreserveChronologicalInputAndProjectedCountsStayDeterministic)
{
    std::vector<GenerationJobHistoryEntry> entries;
    entries.push_back(GenerationJobHistoryEntry{
        .title = L"beta-history",
        .summary = L"Second",
        .status = L"Completed",
        .pathText = L"C:\\outputs\\beta",
        .artifactSummary = L"beta-artifact",
        .inferenceSummary = L"Sampler: Heun | Steps: 64 | Seed: 9001",
    });
    entries.push_back(GenerationJobHistoryEntry{
        .title = L"alpha-history",
        .summary = L"First",
        .status = L"Failed",
        .pathText = L"C:\\outputs\\alpha",
        .artifactSummary = L"alpha-artifact",
        .inferenceSummary = L"Sampler: Euler | Steps: 16 | Seed: 7",
    });

    auto const snapshots = ShellSnapshotState::ConvertHistoryJobEntries(entries);
    Assert::AreEqual(2, static_cast<int>(snapshots.size()));
    Assert::AreEqual(L"beta-history", snapshots.front().title.c_str());
    Assert::AreEqual(L"alpha-history", snapshots.back().title.c_str());
    Assert::AreEqual(
        L"Sampler: Heun | Steps: 64 | Seed: 9001",
        snapshots.front().inferenceSummary.c_str());

    ShellSnapshotState state;
    ShellDataSnapshot snapshot;
    snapshot.libraryTrackTotalCount = 9;
    snapshot.historyJobTotalCount = 7;
    ShellViewProjectedSnapshot projected;
    projected.libraryTracks.resize(3);
    projected.historyJobs.resize(2);
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    Assert::AreEqual(9, static_cast<int>(state.TotalProjectedLibraryTrackCount(false)));
    Assert::AreEqual(3, static_cast<int>(state.TotalProjectedLibraryTrackCount(true)));
    Assert::AreEqual(7, static_cast<int>(state.TotalProjectedHistoryJobCount(false)));
    Assert::AreEqual(2, static_cast<int>(state.TotalProjectedHistoryJobCount(true)));
}

TEST_METHOD(ProjectedTrackUpdatesHonorPolicyAndSignalSearchMembershipChanges)
{
    ShellSnapshotState state;

    ShellDataSnapshot snapshot;
    snapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Alpha",
        .status = L"Generated",
        .badgeText = L"Generated",
        .hasSpatial = false,
        .hasBinaural = true,
        .canQueueGeneration = true,
    });
    snapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 2,
        .title = L"Beta",
        .status = L"Queued",
        .badgeText = L"Queued",
    });

    ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ShellViewProjectionOptions options;
    options.autoDeleteSpatialArtifactEnabled = true;

    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::UpdatedInPlace),
        static_cast<int>(state.UpdateProjectedLibraryTrack(
            state.LatestSnapshot().libraryTracks.front(),
            options)));
    Assert::AreEqual(
        L"Binaural Ready",
        state.ProjectedSnapshot().libraryTracks.front().status.c_str());
    Assert::AreEqual(
        L"Ready",
        state.ProjectedSnapshot().libraryTracks.front().badgeText.c_str());

    ShellSnapshotState searchState;
    ShellDataSnapshot searchSnapshot;
    searchSnapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Alpha",
        .status = L"Queued",
        .badgeText = L"Queued",
    });
    searchSnapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 2,
        .title = L"Beta",
        .status = L"Queued",
        .badgeText = L"Queued",
    });
    ShellViewProjectionOptions searchOptions;
    searchOptions.searchQuery = L"alpha";
    ShellViewProjectedSnapshot searchProjected;
    searchProjected.libraryTracks = BuildProjectedLibraryTracks(
        searchSnapshot.libraryTracks,
        searchOptions);
    searchState.ApplyLoadedSnapshot(std::move(searchSnapshot), std::move(searchProjected));

    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::UpdatedInPlace),
        static_cast<int>(searchState.UpdateProjectedLibraryTrack(
            LibraryTrackSnapshot{
                .trackId = 1,
                .title = L"Alpha (Retagged)",
                .status = L"Completed",
                .badgeText = L"Completed",
            },
            searchOptions)));
    Assert::AreEqual(
        L"Completed",
        searchState.ProjectedSnapshot().libraryTracks.front().status.c_str());
    Assert::AreEqual(
        L"Alpha (Retagged)",
        searchState.ProjectedSnapshot().libraryTracks.front().title.c_str());
    Assert::AreEqual(
        L"Alpha (Retagged)",
        searchState.LatestSnapshot().libraryTracks.front().title.c_str());
    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::NoVisibleChange),
        static_cast<int>(searchState.UpdateProjectedLibraryTrack(
            LibraryTrackSnapshot{
                .trackId = 2,
                .title = L"Beta",
                .status = L"Completed",
                .badgeText = L"Completed",
            },
            searchOptions)));
    Assert::AreEqual(1, static_cast<int>(searchState.ProjectedSnapshot().libraryTracks.size()));

    ShellSnapshotState searchMembershipState;
    ShellDataSnapshot searchMembershipSnapshot;
    searchMembershipSnapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 10,
        .title = L"Atlas",
        .status = L"Queued",
        .badgeText = L"Queued",
    });
    ShellViewProjectionOptions searchMembershipOptions;
    searchMembershipOptions.searchQuery = L"queued";
    ShellViewProjectedSnapshot searchMembershipProjected;
    searchMembershipProjected.libraryTracks = BuildProjectedLibraryTracks(
        searchMembershipSnapshot.libraryTracks,
        searchMembershipOptions);
    searchMembershipState.ApplyLoadedSnapshot(
        std::move(searchMembershipSnapshot),
        std::move(searchMembershipProjected));

    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::RequiresRefresh),
        static_cast<int>(searchMembershipState.UpdateProjectedLibraryTrack(
            LibraryTrackSnapshot{
                .trackId = 10,
                .title = L"Atlas",
                .status = L"Completed",
                .badgeText = L"Completed",
            },
            searchMembershipOptions)));

    std::vector<LibraryTrackSnapshot> batch;
    batch.push_back(LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Alpha",
        .status = L"Completed",
        .badgeText = L"Completed",
        .hasSpatial = false,
        .hasBinaural = true,
        .canQueueGeneration = true,
    });
    batch.push_back(LibraryTrackSnapshot{
        .trackId = 99,
        .title = L"Missing",
    });

    auto const trackOneStatusBeforeFailedBatch =
        state.ProjectedSnapshot().libraryTracks.front().status;
    Assert::AreEqual(
        static_cast<int>(ShellSnapshotProjectionUpdateResult::RequiresRefresh),
        static_cast<int>(state.UpdateProjectedLibraryTracks(batch, options)));
    Assert::AreEqual(
        trackOneStatusBeforeFailedBatch.c_str(),
        state.ProjectedSnapshot().libraryTracks.front().status.c_str());
}
}
;
}
