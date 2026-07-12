#include "TestSupport.h"

#include "LibraryStateDatabase.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"
#include "Shell/Library/LibraryQueueWorkflow.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <filesystem>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

std::vector<Stereo2Spatial::LibraryTrackSnapshot> SeedLibraryWithTracks(
    fs::path const& stateRoot,
    fs::path const& musicRoot,
    std::initializer_list<std::wstring_view> trackNames)
{
    for (auto const& trackName : trackNames)
    {
        Stereo2Spatial::Tests::EnsureFile(musicRoot / L"Album" / (std::wstring(trackName) + L".wav"));
    }

    Stereo2Spatial::EnsureLibraryStateDatabase(stateRoot.wstring());
    Stereo2Spatial::AddLibraryRoot(stateRoot.wstring(), musicRoot.wstring());
    return Stereo2Spatial::LoadLibraryTracks(stateRoot.wstring());
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryQueueWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildSingleLibraryTrackQueuePlanHonorsQueuePolicy)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildDirectBinauralQueuePlanIgnoresLegacyArtifactPolicy)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildBulkLibraryTrackQueuePlanTracksQueuedAndSkippedSelections)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(EnqueueLibraryGenerationPlanRefreshesTracksAndQueue)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(EnqueueLibraryGenerationPlanIsAtomicWhenAnyTrackCannotQueue)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildDeleteLibraryArtifactsPlanTargetsRequestedArtifactsOnly)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(DeleteLibraryArtifactsRefreshesTracks)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(ModifyLibraryQueueJobRefreshesQueueState)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                        TEST_METHOD(BuildSingleLibraryTrackQueuePlanHonorsQueuePolicy){
                                                                                                            std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
                                                                                                                ::Stereo2Spatial::LibraryTrackSnapshot{
                                                                                                                    .trackId = 1,
                                                                                                                    .title = L"Queued",
                                                                                                                    .hasSpatial = false,
                                                                                                                    .hasBinaural = false,
                                                                                                                    .canQueueGeneration = true,
                                                                                                                },
                                                                                                                ::Stereo2Spatial::LibraryTrackSnapshot{
                                                                                                                    .trackId = 2,
                                                                                                                    .title = L"Ready",
                                                                                                                    .hasSpatial = true,
                                                                                                                    .hasBinaural = true,
                                                                                                                    .canQueueGeneration = true,
                                                                                                                },
                                                                                                            };

auto const queuedPlan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
    tracks,
    1,
    false,
    false);
Assert::IsTrue(queuedPlan.failureSummary.empty());
Assert::AreEqual(1, static_cast<int>(queuedPlan.workItems.size()));
Assert::AreEqual(static_cast<int64_t>(1), queuedPlan.workItems[0].trackId);

auto const readyPlan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
    tracks,
    2,
    false,
    false);
Assert::IsTrue(readyPlan.failureSummary.empty());
Assert::AreEqual(1, static_cast<int>(readyPlan.workItems.size()));
Assert::AreEqual(static_cast<int64_t>(2), readyPlan.workItems[0].trackId);
Assert::IsTrue(readyPlan.workItems[0].regenerateSpatialArtifact);
Assert::IsTrue(readyPlan.workItems[0].writeBinauralArtifact);

auto const missingPlan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
    tracks,
    99,
    false,
    false);
Assert::AreEqual(
    L"The selected library track is no longer available in the indexed library.",
    missingPlan.failureSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildDirectBinauralQueuePlanIgnoresLegacyArtifactPolicy)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 1,
            .title = L"Stale Spatial",
            .hasSpatial = true,
            .hasBinaural = false,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .title = L"Direct Ready",
            .hasSpatial = false,
            .hasBinaural = true,
            .canQueueGeneration = true,
        },
    };

    auto const missingDirectPlan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
        tracks,
        1,
        true,
        true,
        s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::IsTrue(missingDirectPlan.failureSummary.empty());
    Assert::AreEqual(1, static_cast<int>(missingDirectPlan.workItems.size()));
    Assert::IsFalse(missingDirectPlan.workItems[0].regenerateSpatialArtifact);
    Assert::IsTrue(missingDirectPlan.workItems[0].writeBinauralArtifact);
    Assert::IsFalse(missingDirectPlan.workItems[0].deleteSpatialArtifactAfterBinaural);

    auto const regenerateDirectPlan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
        tracks,
        2,
        true,
        true,
        s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::IsTrue(regenerateDirectPlan.failureSummary.empty());
    Assert::AreEqual(1, static_cast<int>(regenerateDirectPlan.workItems.size()));
    Assert::IsTrue(regenerateDirectPlan.workItems[0].regenerateSpatialArtifact);
    Assert::IsTrue(regenerateDirectPlan.workItems[0].writeBinauralArtifact);
    Assert::IsFalse(regenerateDirectPlan.workItems[0].deleteSpatialArtifactAfterBinaural);

    auto const readyDirectPlan = ::Stereo2Spatial::BuildBulkLibraryTrackQueuePlan(
        tracks,
        std::vector<int64_t>{2},
        true,
        true,
        false,
        s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::AreEqual(0, static_cast<int>(readyDirectPlan.workItems.size()));
    Assert::AreEqual(1, readyDirectPlan.skippedCount);
}

TEST_METHOD(BuildBulkLibraryTrackQueuePlanTracksQueuedAndSkippedSelections)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 1,
            .title = L"Needs Work",
            .hasSpatial = false,
            .hasBinaural = false,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .title = L"Ready",
            .hasSpatial = true,
            .hasBinaural = true,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 3,
            .title = L"Unavailable",
            .hasSpatial = false,
            .hasBinaural = false,
            .canQueueGeneration = false,
        },
    };

    auto const plan = ::Stereo2Spatial::BuildBulkLibraryTrackQueuePlan(
        tracks,
        std::vector<int64_t>{1, 2, 3},
        false,
        false,
        false);
    Assert::IsTrue(plan.failureSummary.empty());
    Assert::AreEqual(1, static_cast<int>(plan.workItems.size()));
    Assert::AreEqual(static_cast<int64_t>(1), plan.workItems[0].trackId);
    Assert::AreEqual(2, plan.skippedCount);
    Assert::AreEqual(
        L"Queued 1 selected track(s) for generation. Skipped 2 track(s) that already match the current output policy.",
        ::Stereo2Spatial::BuildLibraryGenerationQueueSummary(plan, true).c_str());
}

TEST_METHOD(EnqueueLibraryGenerationPlanRefreshesTracksAndQueue)
{
    TemporaryDirectory temp(L"library_queue_workflow_enqueue");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const modelRoot = temp.Path() / L"external-model";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Queued Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    EnsureValidModelBundle(modelRoot);

    auto const plan = ::Stereo2Spatial::BuildSingleLibraryTrackQueuePlan(
        tracks,
        tracks[0].trackId,
        false,
        false);
    Assert::IsTrue(plan.failureSummary.empty());
    auto const identity = ::Stereo2Spatial::ResolveModelBundleIdentityForQueueing(modelRoot);

    auto const result = ::Stereo2Spatial::EnqueueLibraryGenerationPlan(
        stateRoot.wstring(),
        ::Stereo2Spatial::ShellLibraryGenerationQueueRequest{
            .modelTitle = L"Production Bundle",
            .modelPath = modelRoot.wstring(),
            .modelProvenanceKind = identity.provenanceKind,
            .modelProvenanceValue = identity.provenanceValue,
            .hrtfTitle = L"Included HRTF",
            .hrtfPath = L"E:\\hrtf\\included",
            .generationSolverId = L"heun",
            .generationSolverSteps = 64,
            .generationSamplingOrderId = L"window_major",
            .mixStyle = std::vector<float>{0.2F, 0.6F, 0.8F},
            .mixStyleLabel = L"Balanced",
            .generationSeed = 9001,
        },
        plan);

    Assert::AreEqual(1, static_cast<int>(result.refreshedTracks.size()));
    Assert::IsFalse(result.refreshedTracks[0].canQueueGeneration);
    Assert::AreEqual(1, static_cast<int>(result.refreshedQueue.size()));
    Assert::AreEqual(L"Queued", result.refreshedQueue[0].status.c_str());
    auto const queuedJob = ::Stereo2Spatial::TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());
    Assert::AreEqual(identity.provenanceKind.c_str(), queuedJob->modelProvenanceKind.c_str());
    Assert::AreEqual(identity.provenanceValue.c_str(), queuedJob->modelProvenanceValue.c_str());
    Assert::AreEqual(L"window_major", queuedJob->samplingOrder.c_str());
    Assert::IsTrue(queuedJob->mixStyle.has_value());
    Assert::IsTrue(*queuedJob->mixStyle == std::vector<float>({0.2F, 0.6F, 0.8F}));
    Assert::AreEqual(L"Balanced", queuedJob->mixStyleLabel.c_str());
    Assert::AreEqual(
        L"Queued the selected library track for generation.",
        ::Stereo2Spatial::BuildLibraryGenerationQueueSummary(plan, false).c_str());
}

TEST_METHOD(EnqueueLibraryGenerationPlanIsAtomicWhenAnyTrackCannotQueue)
{
    TemporaryDirectory temp(L"library_queue_workflow_atomic");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const modelRoot = temp.Path() / L"external-model";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"First Track", L"Second Track"});
    Assert::AreEqual(2, static_cast<int>(tracks.size()));

    EnsureValidModelBundle(modelRoot);
    auto const identity = ::Stereo2Spatial::ResolveModelBundleIdentityForQueueing(modelRoot);

    ::Stereo2Spatial::EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        tracks[0].trackId,
        L"Production Bundle",
        modelRoot.wstring(),
        L"Included HRTF",
        L"E:\\hrtf\\included",
        L"heun",
        64,
        9001,
        false,
        true,
        false,
        identity.provenanceKind,
        identity.provenanceValue);

    ::Stereo2Spatial::ShellLibraryGenerationQueuePlan plan;
    plan.workItems.push_back(::Stereo2Spatial::ShellLibraryGenerationQueueWorkItem{
        .trackId = tracks[0].trackId,
        .title = tracks[0].title,
    });
    plan.workItems.push_back(::Stereo2Spatial::ShellLibraryGenerationQueueWorkItem{
        .trackId = tracks[1].trackId,
        .title = tracks[1].title,
    });

    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)::Stereo2Spatial::EnqueueLibraryGenerationPlan(
                                                      stateRoot.wstring(),
                                                      ::Stereo2Spatial::ShellLibraryGenerationQueueRequest{
                                                          .modelTitle = L"Production Bundle",
                                                          .modelPath = modelRoot.wstring(),
                                                          .modelProvenanceKind = identity.provenanceKind,
                                                          .modelProvenanceValue = identity.provenanceValue,
                                                          .hrtfTitle = L"Included HRTF",
                                                          .hrtfPath = L"E:\\hrtf\\included",
                                                          .generationSolverId = L"heun",
                                                          .generationSolverSteps = 64,
                                                          .generationSeed = 9001,
                                                      },
                                                      plan); });

    auto const queue = ::Stereo2Spatial::LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(queue.size()));
    Assert::AreEqual(L"Queued", queue[0].status.c_str());
    auto const secondTrack = ::Stereo2Spatial::LoadLibraryTrack(stateRoot.wstring(), tracks[1].trackId);
    Assert::IsTrue(secondTrack.has_value());
    Assert::IsTrue(secondTrack->canQueueGeneration);
}

TEST_METHOD(BuildDeleteLibraryArtifactsPlanTargetsRequestedArtifactsOnly)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .hasSpatial = false,
            .hasBinaural = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 8,
            .hasSpatial = true,
            .hasBinaural = false,
        },
    };

    auto const plan = ::Stereo2Spatial::BuildDeleteLibraryArtifactsPlan(
        tracks,
        std::vector<int64_t>{7, 8},
        true,
        false);
    Assert::IsTrue(plan.failureSummary.empty());
    Assert::AreEqual(1, static_cast<int>(plan.targetTrackIds.size()));
    Assert::AreEqual(static_cast<int64_t>(8), plan.targetTrackIds[0]);
    Assert::AreEqual(1, plan.skippedCount);
}

TEST_METHOD(DeleteLibraryArtifactsRefreshesTracks)
{
    TemporaryDirectory temp(L"library_queue_workflow_delete");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Artifact Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    ::Stereo2Spatial::EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        tracks[0].trackId,
        L"Production Bundle",
        L"E:\\models\\bundle",
        L"Included HRTF",
        L"E:\\hrtf\\included",
        L"heun",
        64,
        s2s::model::kDefaultInferenceSeed,
        false,
        true,
        false);

    auto const queuedJob = ::Stereo2Spatial::TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());

    auto const outputRoot = fs::path(queuedJob->outputRoot);
    auto const spatialPath = outputRoot / L"spatial_714.wav";
    auto const binauralPath = outputRoot / L"binaural.wav";
    EnsureFile(spatialPath);
    EnsureFile(binauralPath);

    ::Stereo2Spatial::GenerationJobExecutionUpdate update;
    update.statusDetail = L"Completed library generation.";
    update.spatialArtifactPath = spatialPath.wstring();
    update.binauralArtifactPath = binauralPath.wstring();
    ::Stereo2Spatial::CompleteLibraryGenerationJob(
        stateRoot.wstring(),
        queuedJob->queueJobId,
        queuedJob->trackId,
        update);

    auto const refreshedTrack = ::Stereo2Spatial::LoadLibraryTrack(stateRoot.wstring(), tracks[0].trackId);
    Assert::IsTrue(refreshedTrack.has_value());
    Assert::IsTrue(refreshedTrack->hasSpatial);
    Assert::IsTrue(refreshedTrack->hasBinaural);

    auto const plan = ::Stereo2Spatial::BuildDeleteLibraryArtifactsPlan(
        std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{*refreshedTrack},
        std::vector<int64_t>{tracks[0].trackId},
        true,
        true);
    Assert::IsTrue(plan.failureSummary.empty());

    auto const result = ::Stereo2Spatial::DeleteLibraryArtifacts(
        stateRoot.wstring(),
        plan,
        true,
        true);
    Assert::AreEqual(1, result.deletedCount);
    Assert::AreEqual(1, static_cast<int>(result.refreshedTracks.size()));
    Assert::IsFalse(result.refreshedTracks[0].hasSpatial);
    Assert::IsFalse(result.refreshedTracks[0].hasBinaural);
    Assert::AreEqual(
        L"Deleted 1 7.1.4 and binaural files from the selected track(s).",
        ::Stereo2Spatial::BuildDeleteLibraryArtifactsSummary(
            plan,
            result.deletedCount,
            true,
            true)
            .c_str());
}

TEST_METHOD(ModifyLibraryQueueJobRefreshesQueueState)
{
    TemporaryDirectory temp(L"library_queue_workflow_modify");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"First Track", L"Second Track"});
    Assert::AreEqual(2, static_cast<int>(tracks.size()));

    auto const firstTrackId = tracks[0].title == L"First Track" ? tracks[0].trackId : tracks[1].trackId;
    auto const secondTrackId = tracks[0].title == L"Second Track" ? tracks[0].trackId : tracks[1].trackId;

    ::Stereo2Spatial::EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        firstTrackId,
        L"Production Bundle",
        L"E:\\models\\bundle",
        L"Included HRTF",
        L"E:\\hrtf\\included",
        L"heun",
        64,
        s2s::model::kDefaultInferenceSeed,
        false,
        true,
        false);
    ::Stereo2Spatial::EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        secondTrackId,
        L"Production Bundle",
        L"E:\\models\\bundle",
        L"Included HRTF",
        L"E:\\hrtf\\included",
        L"heun",
        64,
        s2s::model::kDefaultInferenceSeed,
        false,
        true,
        false);

    auto const queue = ::Stereo2Spatial::LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));

    auto const result = ::Stereo2Spatial::ModifyLibraryQueueJob(
        stateRoot.wstring(),
        queue[1].queueJobId,
        ::Stereo2Spatial::ShellLibraryQueueMutationAction::Prioritize);

    Assert::IsTrue(result.refreshedTrack.has_value());
    Assert::AreEqual(2, static_cast<int>(result.refreshedQueue.size()));
    Assert::AreEqual(L"Second Track", result.refreshedQueue[0].title.c_str());
    Assert::IsTrue(result.shouldPumpQueue);
    Assert::AreEqual(
        L"Moved the selected job to the front of the queue.",
        result.successSummary.c_str());
}
}
;
}
