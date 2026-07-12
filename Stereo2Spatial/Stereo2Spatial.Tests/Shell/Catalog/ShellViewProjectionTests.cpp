#include "Shell/Catalog/ShellViewProjection.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellViewProjectionTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildProjectedLibraryTracksUsesProjectedPolicyBeforeSearch)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildProjectedQueueAndHistoryHonorSharedSearchRules)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellViewProjectionComposesSharedCollectionBuilders)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(BuildProjectedLibraryTracksUsesProjectedPolicyBeforeSearch){
                                                ShellViewProjectionOptions options;
options.searchQuery = L"binaural ready";
options.autoDeleteSpatialArtifactEnabled = true;

std::vector<LibraryTrackSnapshot> tracks;
tracks.push_back(LibraryTrackSnapshot{
    .trackId = 7,
    .title = L"Alpha",
    .status = L"Generated",
    .badgeText = L"Generated",
    .hasSpatial = false,
    .hasBinaural = true,
    .canQueueGeneration = true,
});

auto const projectedTracks = BuildProjectedLibraryTracks(tracks, options);
Assert::AreEqual(1, static_cast<int>(projectedTracks.size()));
Assert::AreEqual(L"Binaural Ready", projectedTracks.front().status.c_str());
Assert::AreEqual(L"Ready", projectedTracks.front().badgeText.c_str());

ShellViewProjectionOptions directBinauralOptions;
directBinauralOptions.outputMode = s2s::model::SpatialOutputMode::DirectBinaural;
std::vector<LibraryTrackSnapshot> directBinauralTracks;
directBinauralTracks.push_back(LibraryTrackSnapshot{
    .trackId = 8,
    .title = L"Direct",
    .queueActionLabel = L"Queue generation",
    .canQueueGeneration = true,
});

auto const projectedDirectBinauralTracks = BuildProjectedLibraryTracks(
    directBinauralTracks,
    directBinauralOptions);
Assert::AreEqual(1, static_cast<int>(projectedDirectBinauralTracks.size()));
Assert::AreEqual(
    L"Queue binaural",
    projectedDirectBinauralTracks.front().queueActionLabel.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildProjectedQueueAndHistoryHonorSharedSearchRules)
{
    std::vector<LibraryQueueSnapshot> queue;
    queue.push_back(LibraryQueueSnapshot{
        .queueJobId = 1,
        .title = L"Alpha Track",
        .summary = L"Queued for generation.",
        .status = L"Queued",
        .pathText = L"C:\\music\\alpha.wav",
    });
    queue.push_back(LibraryQueueSnapshot{
        .queueJobId = 2,
        .title = L"Beta Track",
        .summary = L"Failed attempt.",
        .status = L"Failed",
        .pathText = L"C:\\music\\beta.wav",
    });

    auto const projectedQueue = BuildProjectedLibraryQueue(queue, L"failed");
    Assert::AreEqual(1, static_cast<int>(projectedQueue.size()));
    Assert::AreEqual(static_cast<int64_t>(2), projectedQueue.front().queueJobId);

    std::vector<HistoryJobSnapshot> history;
    history.push_back(HistoryJobSnapshot{
        .title = L"Gamma",
        .summary = L"Completed job",
        .status = L"Completed",
        .pathText = L"C:\\outputs\\gamma",
        .artifactSummary = L"Spatial + binaural",
        .inferenceSummary = L"Sampler: Heun | Steps: 64 | Seed: 9001",
    });
    history.push_back(HistoryJobSnapshot{
        .title = L"Delta",
        .summary = L"Failed job",
        .status = L"Failed",
        .pathText = L"C:\\outputs\\delta",
        .artifactSummary = L"Failure log",
    });

    auto const projectedHistory = BuildProjectedHistoryJobs(history, L"spatial");
    Assert::AreEqual(1, static_cast<int>(projectedHistory.size()));
    Assert::AreEqual(L"Gamma", projectedHistory.front().title.c_str());

    auto const projectedHistoryByInference = BuildProjectedHistoryJobs(history, L"9001");
    Assert::AreEqual(1, static_cast<int>(projectedHistoryByInference.size()));
    Assert::AreEqual(L"Gamma", projectedHistoryByInference.front().title.c_str());
}

TEST_METHOD(BuildShellViewProjectionComposesSharedCollectionBuilders)
{
    ShellDataSnapshot snapshot;
    snapshot.libraryRoots.push_back(LibraryRootSnapshot{
        .title = L"Archive",
        .summary = L"Primary root",
        .pathText = L"C:\\music",
    });
    snapshot.libraryTracks.push_back(LibraryTrackSnapshot{
        .trackId = 5,
        .title = L"Fifth Track",
        .status = L"Missing",
        .badgeText = L"Missing",
        .pathText = L"C:\\music\\fifth.wav",
    });
    snapshot.libraryQueue.push_back(LibraryQueueSnapshot{
        .queueJobId = 4,
        .title = L"Queued Fifth",
        .summary = L"Retry pending",
        .status = L"Queued",
        .pathText = L"C:\\music\\fifth.wav",
    });
    snapshot.historyJobs.push_back(HistoryJobSnapshot{
        .title = L"Fifth History",
        .summary = L"Completed",
        .status = L"Completed",
        .pathText = L"C:\\outputs\\fifth",
        .artifactSummary = L"Fifth artifact",
    });
    snapshot.modelInventory.push_back(ModelInventorySnapshot{
        .title = L"Recommended Bundle",
        .summary = L"Store-approved",
        .status = L"Ready",
        .pathText = L"C:\\models\\recommended",
        .contractSummary = L"Pinned revision",
        .hasCapabilities = true,
        .architecture = s2s::model::SpatialModelArchitecture::Waveform,
        .outputMode = s2s::model::SpatialOutputMode::DirectBinaural,
        .targetChannels = 2,
        .sampleRate = 24000,
        .channelLayout = L"binaural",
    });

    ShellViewProjectionOptions options;
    options.searchQuery = L"fifth";

    auto const projected = BuildShellViewProjection(snapshot, options);
    Assert::AreEqual(0, static_cast<int>(projected.libraryRoots.size()));
    Assert::AreEqual(1, static_cast<int>(projected.libraryTracks.size()));
    Assert::AreEqual(1, static_cast<int>(projected.libraryQueue.size()));
    Assert::AreEqual(1, static_cast<int>(projected.historyJobs.size()));
    Assert::AreEqual(0, static_cast<int>(projected.modelInventory.size()));

    options.searchQuery = L"direct binaural";
    auto const capabilityProjection = BuildShellViewProjection(snapshot, options);
    Assert::AreEqual(1, static_cast<int>(capabilityProjection.modelInventory.size()));
    Assert::IsTrue(capabilityProjection.modelInventory.front().hasCapabilities);
}
}
;
}
