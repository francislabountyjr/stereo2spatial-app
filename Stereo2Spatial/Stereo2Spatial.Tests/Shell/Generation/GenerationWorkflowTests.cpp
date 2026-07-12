#include "TestSupport.h"

#include "LibraryStateDatabase.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"
#include "Shell/Generation/GenerationWorkflow.h"
#include "Shell/Library/LibraryQueueWorkflow.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <memory>
#include <string>

#include <winrt/base.h>
#include <winsqlite/winsqlite3.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
using RawDbHandle = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

void ExecuteRawSql(sqlite3* db, char const* sql)
{
    char* errorMessage = nullptr;
    auto const result = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);
    if (result != SQLITE_OK)
    {
        std::string message = errorMessage != nullptr ? errorMessage : "SQLite execution failed.";
        sqlite3_free(errorMessage);
        throw std::runtime_error(message);
    }
}

RawDbHandle OpenRawDatabase(fs::path const& stateRoot)
{
    sqlite3* rawDb = nullptr;
    auto const path = stateRoot / L"library.sqlite3";
    auto const utf8Path = winrt::to_string(winrt::hstring(path.native()));
    auto const openResult = sqlite3_open_v2(
        utf8Path.c_str(),
        &rawDb,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr);
    RawDbHandle db(rawDb, sqlite3_close);
    if (openResult != SQLITE_OK || !db)
    {
        auto const message = rawDb != nullptr ? sqlite3_errmsg(rawDb) : "Failed to open SQLite database.";
        throw std::runtime_error(message);
    }

    sqlite3_extended_result_codes(db.get(), 1);
    return db;
}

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
TEST_CLASS(ShellGenerationWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueuedLibraryGenerationJobCompletesAndRefreshesCollections)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueuedLibraryGenerationJobFailsAndMarksTerminalState)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueuedLibraryGenerationJobCancelsAndPreservesTrackState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueuedLibraryGenerationJobCarriesQueuedModelMetadataWithoutPerRunIntegrityChecks)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueuedLibraryGenerationJobStopsQueueProcessingWhenTerminalStatePersistenceFails)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(ExecuteQueuedLibraryGenerationJobCompletesAndRefreshesCollections){
                                                                        TemporaryDirectory temp(L"queue_workflow_success");
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";

fs::create_directories(stateRoot);
auto const tracks = SeedLibraryWithTracks(
    stateRoot,
    musicRoot,
    {L"Workflow Track"});
Assert::AreEqual(1, static_cast<int>(tracks.size()));

EnqueueLibraryTrackGeneration(
    stateRoot.wstring(),
    tracks[0].trackId,
    L"Production Bundle",
    L"E:\\models\\bundle",
    L"Included HRTF",
    L"E:\\hrtf\\included",
    L"heun",
    64,
    9001,
    false,
    true,
    false,
    L"",
    L"",
    L"window_major",
    std::vector<float>{0.2F, 0.6F, 0.8F},
    L"Balanced");

auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
Assert::IsTrue(queuedJob.has_value());

bool progressReported = false;
auto const result = ExecuteQueuedLibraryGenerationJob(
    stateRoot.wstring(),
    *queuedJob,
    "gpu",
    120,
    [&](std::wstring_view const statusDetail)
    {
        progressReported = true;
        Assert::AreEqual(L"Preparing native generation.", statusDetail.data());
    },
    [](PreparedGenerationJob const& job, GenerationJobProgressCallback const& progressCallback, GenerationJobCancellationCallback const&)
    {
        Assert::AreEqual(static_cast<int64_t>(9001), job.generationSeed);
        Assert::AreEqual(L"window_major", job.samplingOrder.c_str());
        Assert::IsTrue(job.mixStyle.has_value());
        Assert::IsTrue(*job.mixStyle == std::vector<float>({0.2F, 0.6F, 0.8F}));
        Assert::AreEqual(L"Balanced", job.mixStyleLabel.c_str());
        auto const outputRoot = fs::path(job.outputRoot);
        auto const spatialPath = outputRoot / L"spatial_714.wav";
        auto const binauralPath = outputRoot / L"binaural.wav";
        Tests::EnsureFile(spatialPath);
        Tests::EnsureFile(binauralPath);
        progressCallback(L"Preparing native generation.");

        GenerationJobExecutionUpdate update;
        update.statusDetail = L"Completed native generation.";
        update.spatialArtifactPath = spatialPath.wstring();
        update.binauralArtifactPath = binauralPath.wstring();
        return update;
    });

Assert::IsTrue(progressReported);
Assert::IsTrue(result.completed);
Assert::IsFalse(result.failed);
Assert::IsTrue(result.refreshedCollections);
Assert::IsTrue(result.refreshedTrack.has_value());
Assert::IsTrue(result.refreshedTrack->hasSpatial);
Assert::IsTrue(result.refreshedTrack->hasBinaural);
Assert::AreEqual(0, static_cast<int>(result.refreshedQueue.size()));
Assert::AreEqual(1, static_cast<int>(result.refreshedHistoryState.entries.size()));
Assert::AreEqual(L"Completed", result.refreshedHistoryState.entries[0].status.c_str());
Assert::IsTrue(result.terminalSummary.find(L"Completed queued generation") != std::wstring::npos);

auto const searchMatches = LoadLibraryTracksMatching(
    stateRoot.wstring(),
    L"spatial + binaural",
    false,
    false);
Assert::AreEqual(1, static_cast<int>(searchMatches.size()));
Assert::AreEqual(tracks[0].trackId, searchMatches.front().trackId);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteQueuedLibraryGenerationJobFailsAndMarksTerminalState)
{
    TemporaryDirectory temp(L"queue_workflow_failure");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Workflow Failure Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    EnqueueLibraryTrackGeneration(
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

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());

    auto const result = ExecuteQueuedLibraryGenerationJob(
        stateRoot.wstring(),
        *queuedJob,
        "cpu",
        120,
        {},
        [](PreparedGenerationJob const&, GenerationJobProgressCallback const&, GenerationJobCancellationCallback const&) -> GenerationJobExecutionUpdate
        {
            throw std::runtime_error("Intentional queue failure.");
        });

    Assert::IsFalse(result.completed);
    Assert::IsTrue(result.failed);
    Assert::IsTrue(result.refreshedCollections);
    Assert::IsTrue(result.refreshedTrack.has_value());
    Assert::AreEqual(L"Failed", result.refreshedTrack->status.c_str());
    Assert::AreEqual(1, static_cast<int>(result.refreshedQueue.size()));
    Assert::AreEqual(L"Failed", result.refreshedQueue[0].status.c_str());
    Assert::AreEqual(1, static_cast<int>(result.refreshedHistoryState.entries.size()));
    Assert::AreEqual(L"Failed", result.refreshedHistoryState.entries[0].status.c_str());
    Assert::IsTrue(result.terminalSummary.find(L"Intentional queue failure.") != std::wstring::npos);

    auto const searchMatches = LoadLibraryTracksMatching(
        stateRoot.wstring(),
        L"needs retry",
        false,
        false);
    Assert::AreEqual(1, static_cast<int>(searchMatches.size()));
    Assert::AreEqual(tracks[0].trackId, searchMatches.front().trackId);
}

TEST_METHOD(ExecuteQueuedLibraryGenerationJobCancelsAndPreservesTrackState)
{
    TemporaryDirectory temp(L"queue_workflow_cancel");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Workflow Cancel Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    EnqueueLibraryTrackGeneration(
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

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());

    CancelLibraryGenerationJob(stateRoot.wstring(), queuedJob->queueJobId);

    auto const queueWhileCancelling = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(queueWhileCancelling.size()));
    Assert::AreEqual(L"Running", queueWhileCancelling[0].status.c_str());
    Assert::IsFalse(queueWhileCancelling[0].canCancel);
    Assert::IsTrue(queueWhileCancelling[0].summary.find(L"Cancellation requested") != std::wstring::npos);

    auto const result = ExecuteQueuedLibraryGenerationJob(
        stateRoot.wstring(),
        *queuedJob,
        "cpu",
        120,
        {},
        [](PreparedGenerationJob const&, GenerationJobProgressCallback const&, GenerationJobCancellationCallback const& cancellationCallback) -> GenerationJobExecutionUpdate
        {
            Assert::IsTrue(static_cast<bool>(cancellationCallback));
            Assert::IsTrue(cancellationCallback());
            throw GenerationCancelledException("Generation was cancelled at a safe checkpoint.");
        });

    Assert::IsFalse(result.completed);
    Assert::IsFalse(result.failed);
    Assert::IsTrue(result.cancelled);
    Assert::IsTrue(result.refreshedCollections);
    Assert::IsTrue(result.refreshedTrack.has_value());
    Assert::AreEqual(L"Source Only", result.refreshedTrack->status.c_str());
    Assert::AreEqual(1, static_cast<int>(result.refreshedQueue.size()));
    Assert::AreEqual(L"Cancelled", result.refreshedQueue[0].status.c_str());
    Assert::IsTrue(result.refreshedQueue[0].canRetry);
    Assert::AreEqual(1, static_cast<int>(result.refreshedHistoryState.entries.size()));
    Assert::AreEqual(L"Cancelled", result.refreshedHistoryState.entries[0].status.c_str());
    Assert::IsTrue(result.terminalSummary.find(L"Cancelled queued generation") != std::wstring::npos);

    auto const searchMatches = LoadLibraryTracksMatching(
        stateRoot.wstring(),
        L"source only",
        false,
        false);
    Assert::AreEqual(1, static_cast<int>(searchMatches.size()));
    Assert::AreEqual(tracks[0].trackId, searchMatches.front().trackId);
}

TEST_METHOD(ExecuteQueuedLibraryGenerationJobCarriesQueuedModelMetadataWithoutPerRunIntegrityChecks)
{
    TemporaryDirectory temp(L"queue_workflow_current_model_path");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const modelRoot = temp.Path() / L"external-model";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Workflow Drift Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    Tests::EnsureValidModelBundle(modelRoot);
    auto const identity = ResolveModelBundleIdentityForQueueing(modelRoot);

    ShellLibraryGenerationQueueRequest request;
    request.modelTitle = L"External Bundle";
    request.modelPath = modelRoot.wstring();
    request.modelProvenanceKind = identity.provenanceKind;
    request.modelProvenanceValue = identity.provenanceValue;
    request.hrtfTitle = L"Included HRTF";
    request.hrtfPath = L"E:\\hrtf\\included";
    request.generationSolverId = L"heun";
    request.generationSolverSteps = 64;

    ShellLibraryGenerationQueuePlan plan;
    plan.workItems.push_back(ShellLibraryGenerationQueueWorkItem{
        .trackId = tracks[0].trackId,
        .title = tracks[0].title,
    });

    auto const enqueueResult = EnqueueLibraryGenerationPlan(
        stateRoot.wstring(),
        request,
        plan);
    Assert::AreEqual(1, static_cast<int>(enqueueResult.refreshedQueue.size()));

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());
    Assert::AreEqual(identity.provenanceKind.c_str(), queuedJob->modelProvenanceKind.c_str());
    Assert::AreEqual(identity.provenanceValue.c_str(), queuedJob->modelProvenanceValue.c_str());

    Tests::EnsureFile(modelRoot / L"model.safetensors", "drifted-model-weights");
    bool executorCalled = false;

    auto const result = ExecuteQueuedLibraryGenerationJob(
        stateRoot.wstring(),
        *queuedJob,
        "cpu",
        120,
        {},
        [&executorCalled, modelRoot](PreparedGenerationJob const& job, GenerationJobProgressCallback const&, GenerationJobCancellationCallback const&)
        {
            executorCalled = true;
            Assert::AreEqual(modelRoot.wstring().c_str(), job.modelPath.c_str());

            auto const outputRoot = fs::path(job.outputRoot);
            auto const spatialPath = outputRoot / L"spatial_714.wav";
            auto const binauralPath = outputRoot / L"binaural.wav";
            Tests::EnsureFile(spatialPath);
            Tests::EnsureFile(binauralPath);

            GenerationJobExecutionUpdate update;
            update.statusDetail = L"Completed native generation.";
            update.spatialArtifactPath = spatialPath.wstring();
            update.binauralArtifactPath = binauralPath.wstring();
            return update;
        });

    Assert::IsTrue(executorCalled);
    Assert::IsTrue(result.completed);
    Assert::IsFalse(result.failed);
    Assert::IsTrue(result.refreshedCollections);
    Assert::IsTrue(result.refreshedTrack.has_value());
    Assert::IsTrue(result.refreshedTrack->hasSpatial);
    Assert::IsTrue(result.refreshedTrack->hasBinaural);
    Assert::AreEqual(0, static_cast<int>(result.refreshedQueue.size()));
    Assert::AreEqual(1, static_cast<int>(result.refreshedHistoryState.entries.size()));
    Assert::AreEqual(L"Completed", result.refreshedHistoryState.entries[0].status.c_str());
    Assert::IsTrue(result.terminalSummary.find(L"Completed queued generation") != std::wstring::npos);
}

TEST_METHOD(ExecuteQueuedLibraryGenerationJobStopsQueueProcessingWhenTerminalStatePersistenceFails)
{
    TemporaryDirectory temp(L"queue_workflow_persist_failure");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Workflow Persist Failure Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        tracks[0].trackId,
        L"Production Bundle",
        L"E:\\models\\bundle",
        L"Included HRTF",
        L"E:\\hrtf\\included",
        L"heun",
        64,
        9001,
        false,
        true,
        false);

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(queuedJob.has_value());

    RawDbHandle lockedDb(nullptr, sqlite3_close);
    try
    {
        auto const result = ExecuteQueuedLibraryGenerationJob(
            stateRoot.wstring(),
            *queuedJob,
            "cpu",
            120,
            {},
            [&](PreparedGenerationJob const& job, GenerationJobProgressCallback const&, GenerationJobCancellationCallback const&)
            {
                lockedDb = OpenRawDatabase(stateRoot);
                ExecuteRawSql(lockedDb.get(), "BEGIN IMMEDIATE TRANSACTION;");

                auto const outputRoot = fs::path(job.outputRoot);
                auto const spatialPath = outputRoot / L"spatial_714.wav";
                auto const binauralPath = outputRoot / L"binaural.wav";
                Tests::EnsureFile(spatialPath);
                Tests::EnsureFile(binauralPath);

                GenerationJobExecutionUpdate update;
                update.statusDetail = L"Completed native generation.";
                update.spatialArtifactPath = spatialPath.wstring();
                update.binauralArtifactPath = binauralPath.wstring();
                return update;
            });

        Assert::IsFalse(result.completed);
        Assert::IsTrue(result.failed);
        Assert::IsTrue(result.stopQueueProcessing);
    }
    catch (...)
    {
        if (lockedDb)
        {
            ExecuteRawSql(lockedDb.get(), "ROLLBACK;");
        }
        throw;
    }

    if (lockedDb)
    {
        ExecuteRawSql(lockedDb.get(), "ROLLBACK;");
    }
}
}
;
}
