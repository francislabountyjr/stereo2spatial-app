#include "TestSupport.h"

#include "GenerationHistoryDatabase.h"
#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "LibraryStateDatabase.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <memory>

#include <winrt/base.h>
#include <winsqlite/winsqlite3.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;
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

std::wstring NormalizePath(fs::path const& path)
{
    auto normalized = path.lexically_normal().native();
    std::replace(normalized.begin(), normalized.end(), L'/', L'\\');
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(::towlower(character));
        });
    return normalized;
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

HistoryDb::PreparedJob MakePreparedJob(
    fs::path const& stateRoot,
    std::wstring_view sessionName)
{
    HistoryDb::PreparedJob job;
    job.sessionName = std::wstring(sessionName);
    job.inputTitle = L"Input Track";
    job.inputPath = (stateRoot / L"inputs" / L"input.wav").wstring();
    job.modelTitle = L"Production Bundle";
    job.modelPath = (stateRoot / L"models" / L"bundle").wstring();
    job.hrtfTitle = L"Included HRTF";
    job.hrtfPath = (stateRoot / L"BundledHrtf" / L"hrir_l2702_714").wstring();
    job.outputRoot = (stateRoot / L"outputs" / sessionName).wstring();
    return job;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellDataDiscoveryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellDataSnapshotSearchLoadsFilteredTrackAndHistoryPages)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellDataSnapshotSearchUsesProjectedTrackPolicyTerms)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellDataSnapshotDefersFullInventoryEnumerationButKeepsSelectedEntries)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellDataSnapshotUsesFriendlyTitleForManagedHuggingFaceBundles)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellDataSnapshotReportsDegradedStateRootHealth)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(RecoverInterruptedGenerationStateRepairsQueueAndHistory)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(LoadShellDataSnapshotSearchLoadsFilteredTrackAndHistoryPages){
                                                                                    TemporaryDirectory temp(L"shell_data_snapshot");
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";
auto const managedModelsRoot = stateRoot / L"models";

fs::create_directories(stateRoot);
fs::create_directories(managedModelsRoot);
auto const tracks = SeedLibraryWithTracks(
    stateRoot,
    musicRoot,
    {L"Alpha Track", L"Beta Track", L"Gamma Track", L"Needle Track"});
Assert::AreEqual(4, static_cast<int>(tracks.size()));

HistoryDb::EnsureDatabase(stateRoot.wstring());
for (auto const& sessionName : {L"alpha-history", L"beta-history", L"gamma-history", L"needle-history"})
{
    auto job = MakePreparedJob(stateRoot, sessionName);
    auto const jobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), job);
    HistoryDb::FailJob(stateRoot.wstring(), jobId, L"Intentional test failure.");
}

Stereo2Spatial::Tests::EnsureValidModelBundle(managedModelsRoot / L"Managed Alpha");
Stereo2Spatial::Tests::EnsureValidModelBundle(managedModelsRoot / L"Needle Model");

Stereo2Spatial::ShellDataLoadOptions pagedLoad;
pagedLoad.initialLibraryTrackCount = 2;
pagedLoad.initialHistoryJobCount = 2;
pagedLoad.loadModelInventory = false;

auto baselineSnapshot = Stereo2Spatial::LoadShellDataSnapshot(
    stateRoot.wstring(),
    L"",
    pagedLoad);
Assert::AreEqual(4, static_cast<int>(baselineSnapshot.libraryTrackTotalCount));
Assert::AreEqual(2, static_cast<int>(baselineSnapshot.libraryTracks.size()));
Assert::IsFalse(baselineSnapshot.libraryTracksFullyLoaded);
Assert::AreEqual(4, static_cast<int>(baselineSnapshot.historyJobTotalCount));
Assert::AreEqual(2, static_cast<int>(baselineSnapshot.historyJobs.size()));
Assert::IsFalse(baselineSnapshot.historyJobsFullyLoaded);
Assert::AreEqual(2, static_cast<int>(baselineSnapshot.modelInventoryTotalCount));
Assert::AreEqual(0, static_cast<int>(baselineSnapshot.modelInventory.size()));
Assert::IsFalse(baselineSnapshot.modelInventoryFullyLoaded);

pagedLoad.searchQuery = L"needle";
auto searchSnapshot = Stereo2Spatial::LoadShellDataSnapshot(
    stateRoot.wstring(),
    L"",
    pagedLoad);

Assert::AreEqual(1, static_cast<int>(searchSnapshot.libraryTrackTotalCount));
Assert::AreEqual(1, static_cast<int>(searchSnapshot.libraryTracks.size()));
Assert::IsTrue(searchSnapshot.libraryTracksFullyLoaded);
Assert::AreEqual(L"Needle Track", searchSnapshot.libraryTracks.front().title.c_str());
Assert::AreEqual(1, static_cast<int>(searchSnapshot.historyJobTotalCount));
Assert::AreEqual(1, static_cast<int>(searchSnapshot.historyJobs.size()));
Assert::IsTrue(searchSnapshot.historyJobsFullyLoaded);
Assert::AreEqual(L"needle-history", searchSnapshot.historyJobs.front().title.c_str());
Assert::AreEqual(2, static_cast<int>(searchSnapshot.modelInventoryTotalCount));
Assert::AreEqual(0, static_cast<int>(searchSnapshot.modelInventory.size()));
Assert::IsFalse(searchSnapshot.modelInventoryFullyLoaded);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LoadShellDataSnapshotSearchUsesProjectedTrackPolicyTerms)
{
    TemporaryDirectory temp(L"shell_data_policy_search");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Policy Needle", L"Control Track"});
    Assert::AreEqual(2, static_cast<int>(tracks.size()));

    auto db = OpenRawDatabase(stateRoot);
    ExecuteRawSql(
        db.get(),
        "UPDATE library_tracks "
        "SET has_spatial = 0, has_binaural = 1, generation_state = 'generated' "
        "WHERE title = 'Policy Needle';");

    Stereo2Spatial::ShellDataLoadOptions loadOptions;
    loadOptions.searchQuery = L"binaural ready";
    loadOptions.autoDeleteSpatialArtifactEnabled = true;
    loadOptions.initialLibraryTrackCount = 2;

    auto const snapshot = Stereo2Spatial::LoadShellDataSnapshot(
        stateRoot.wstring(),
        L"",
        loadOptions);

    Assert::AreEqual(1, static_cast<int>(snapshot.libraryTrackTotalCount));
    Assert::AreEqual(1, static_cast<int>(snapshot.libraryTracks.size()));
    Assert::AreEqual(L"Policy Needle", snapshot.libraryTracks.front().title.c_str());
}

TEST_METHOD(LoadShellDataSnapshotDefersFullInventoryEnumerationButKeepsSelectedEntries)
{
    TemporaryDirectory temp(L"shell_data_model_inventory");
    auto const stateRoot = temp.Path() / L"state";
    auto const managedModelsRoot = stateRoot / L"models";
    auto const externalModelRoot = temp.Path() / L"external-model";

    fs::create_directories(managedModelsRoot);

    Stereo2Spatial::Tests::EnsureValidModelBundle(managedModelsRoot / L"Managed Alpha");
    Stereo2Spatial::Tests::EnsureValidModelBundle(managedModelsRoot / L"Managed Beta");
    Stereo2Spatial::Tests::EnsureValidModelBundle(externalModelRoot);

    Stereo2Spatial::ShellDataLoadOptions deferredLoad;
    deferredLoad.searchQuery = L"managed";
    deferredLoad.loadModelInventory = false;

    auto const snapshot = Stereo2Spatial::LoadShellDataSnapshot(
        stateRoot.wstring(),
        externalModelRoot.wstring(),
        deferredLoad);

    Assert::AreEqual(3, static_cast<int>(snapshot.modelInventoryTotalCount));
    Assert::AreEqual(1, static_cast<int>(snapshot.modelInventory.size()));
    Assert::IsFalse(snapshot.modelInventoryFullyLoaded);
    Assert::AreEqual(
        NormalizePath(externalModelRoot).c_str(),
        NormalizePath(fs::path(snapshot.modelInventory.front().pathText)).c_str());
    Assert::IsTrue(snapshot.modelInventory.front().hasCapabilities);
    Assert::IsTrue(
        snapshot.modelInventory.front().architecture ==
        s2s::model::SpatialModelArchitecture::LegacyVae);
    Assert::IsTrue(
        snapshot.modelInventory.front().outputMode ==
        s2s::model::SpatialOutputMode::SpeakerLayout);
    Assert::IsTrue(snapshot.modelInventory.front().requiresVae);
    Assert::AreEqual(12, snapshot.modelInventory.front().targetChannels);
    Assert::AreEqual(0, snapshot.modelInventory.front().mixStyleDim);
    Assert::AreEqual(48000, snapshot.modelInventory.front().sampleRate);
    Assert::AreEqual(L"7.1.4", snapshot.modelInventory.front().channelLayout.c_str());
}

TEST_METHOD(LoadShellDataSnapshotUsesFriendlyTitleForManagedHuggingFaceBundles)
{
    TemporaryDirectory temp(L"shell_data_huggingface_model_title");
    auto const stateRoot = temp.Path() / L"state";
    auto const managedModelsRoot = stateRoot / L"models";
    auto const managedBundleRoot =
        managedModelsRoot / L"francislabounty_stereo2spatial-v1_fe6683ab883474fabd38e83cbbdd6f72fbf5c903";

    fs::create_directories(managedModelsRoot);
    Stereo2Spatial::Tests::EnsureValidModelBundle(managedBundleRoot);
    Stereo2Spatial::Tests::EnsureFile(
        Stereo2Spatial::HuggingFaceBundleInstallManifestPath(managedBundleRoot),
        R"json({
  "provider": "huggingface",
  "repo_id": "francislabounty/stereo2spatial-v1",
  "display_name": "stereo2spatial-v1",
  "resolved_revision": "fe6683ab883474fabd38e83cbbdd6f72fbf5c903"
})json");

    Stereo2Spatial::ShellDataLoadOptions loadOptions;
    loadOptions.loadModelInventory = true;

    auto const snapshot = Stereo2Spatial::LoadShellDataSnapshot(
        stateRoot.wstring(),
        L"",
        loadOptions);

    Assert::AreEqual(1, static_cast<int>(snapshot.modelInventoryTotalCount));
    Assert::AreEqual(1, static_cast<int>(snapshot.modelInventory.size()));
    Assert::AreEqual(L"stereo2spatial-v1", snapshot.modelInventory.front().title.c_str());
}

TEST_METHOD(LoadShellDataSnapshotReportsDegradedStateRootHealth)
{
    TemporaryDirectory temp(L"shell_data_state_root_health");
    auto const stateRoot = temp.Path() / L"state";

    fs::create_directories(stateRoot);
    Stereo2Spatial::Tests::EnsureFile(stateRoot / L"logs", "blocked");

    Stereo2Spatial::ShellDataLoadOptions loadOptions;
    loadOptions.loadModelInventory = false;

    auto const snapshot = Stereo2Spatial::LoadShellDataSnapshot(
        stateRoot.wstring(),
        L"",
        loadOptions);

    Assert::IsFalse(snapshot.healthWarningSummary.empty());
    Assert::IsTrue(
        snapshot.healthWarningSummary.find(L"Startup is degraded") != std::wstring::npos);
    Assert::IsTrue(
        snapshot.healthWarningSummary.find(L"required state folder") != std::wstring::npos);
}

TEST_METHOD(RecoverInterruptedGenerationStateRepairsQueueAndHistory)
{
    TemporaryDirectory temp(L"shell_recovery");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Alpha Track", L"Beta Track", L"Gamma Track"});
    Assert::AreEqual(3, static_cast<int>(tracks.size()));

    auto const findTrackId =
        [&](std::wstring_view title)
    {
        auto const match = std::find_if(
            tracks.begin(),
            tracks.end(),
            [title](Stereo2Spatial::LibraryTrackSnapshot const& track)
            {
                return track.title == title;
            });
        Assert::IsTrue(match != tracks.end());
        return match->trackId;
    };

    auto const alphaTrackId = findTrackId(L"Alpha Track");
    auto const betaTrackId = findTrackId(L"Beta Track");
    auto const gammaTrackId = findTrackId(L"Gamma Track");

    HistoryDb::EnsureDatabase(stateRoot.wstring());

    auto const enqueueTrack =
        [&](int64_t trackId)
    {
        EnqueueLibraryTrackGeneration(
            stateRoot.wstring(),
            trackId,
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
    };

    enqueueTrack(alphaTrackId);
    enqueueTrack(betaTrackId);
    enqueueTrack(gammaTrackId);

    auto const alphaQueueJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    auto const betaQueueJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    auto const gammaQueueJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(alphaQueueJob.has_value());
    Assert::IsTrue(betaQueueJob.has_value());
    Assert::IsTrue(gammaQueueJob.has_value());

    auto const makeQueueBackedShellJob =
        [&](Stereo2Spatial::QueuedLibraryGenerationJob const& queueJob, std::wstring_view sessionName)
    {
        HistoryDb::PreparedJob shellJob;
        shellJob.sessionName = std::wstring(sessionName);
        shellJob.inputTitle = queueJob.title;
        shellJob.inputPath = queueJob.sourcePath;
        shellJob.modelTitle = queueJob.modelTitle;
        shellJob.modelPath = queueJob.modelPath;
        shellJob.hrtfTitle = queueJob.hrtfTitle;
        shellJob.hrtfPath = queueJob.hrtfPath;
        shellJob.outputRoot = queueJob.outputRoot;
        shellJob.queueJobId = queueJob.queueJobId;
        shellJob.queueAttempt = queueJob.queueAttempt;
        return shellJob;
    };

    auto alphaShellJob = makeQueueBackedShellJob(*alphaQueueJob, L"Alpha Recovery Session");
    auto const alphaShellJobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), alphaShellJob);
    BindLibraryGenerationJobHistory(
        stateRoot.wstring(),
        alphaQueueJob->queueJobId,
        alphaQueueJob->queueAttempt,
        alphaShellJobId);
    HistoryDb::MarkJobRunning(stateRoot.wstring(), alphaShellJobId, L"Running inference.");

    auto betaShellJob = makeQueueBackedShellJob(*betaQueueJob, L"Beta Recovery Session");
    auto const betaShellJobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), betaShellJob);
    BindLibraryGenerationJobHistory(
        stateRoot.wstring(),
        betaQueueJob->queueJobId,
        betaQueueJob->queueAttempt,
        betaShellJobId);
    HistoryDb::MarkJobRunning(stateRoot.wstring(), betaShellJobId, L"Running inference.");

    auto standaloneJob = MakePreparedJob(stateRoot, L"Standalone Recovery Session");
    auto const standaloneJobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), standaloneJob);
    HistoryDb::MarkJobRunning(stateRoot.wstring(), standaloneJobId, L"Running direct generation.");

    auto const betaOutputRoot = fs::path(betaQueueJob->outputRoot);
    auto const betaSpatialPath = betaOutputRoot / L"spatial_714.wav";
    auto const betaBinauralPath = betaOutputRoot / L"binaural.wav";
    EnsureFile(betaSpatialPath);
    EnsureFile(betaBinauralPath);

    HistoryDb::ExecutionUpdate betaUpdate;
    betaUpdate.statusDetail = L"Completed library generation.";
    betaUpdate.spatialArtifactPath = betaSpatialPath.wstring();
    betaUpdate.binauralArtifactPath = betaBinauralPath.wstring();
    CompleteLibraryGenerationJob(
        stateRoot.wstring(),
        betaQueueJob->queueJobId,
        betaQueueJob->trackId,
        betaUpdate);

    auto const summary = RecoverInterruptedGenerationState(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(summary.completedShellJobs));
    Assert::AreEqual(3, static_cast<int>(summary.failedShellJobs));
    Assert::AreEqual(2, static_cast<int>(summary.failedLibraryJobs));

    auto const history = HistoryDb::LoadHistory(stateRoot.wstring());
    Assert::AreEqual(4, static_cast<int>(history.size()));

    auto const findHistory =
        [&](std::wstring_view title) -> HistoryDb::HistoryEntry const&
    {
        auto const match = std::find_if(
            history.begin(),
            history.end(),
            [title](HistoryDb::HistoryEntry const& entry)
            {
                return entry.title == title;
            });
        Assert::IsTrue(match != history.end());
        return *match;
    };

    auto const& alphaHistory = findHistory(L"Alpha Recovery Session");
    Assert::AreEqual(L"Failed", alphaHistory.status.c_str());
    Assert::IsTrue(alphaHistory.summary.find(L"app closed before it finished") != std::wstring::npos);

    auto const& betaHistory = findHistory(L"Beta Recovery Session");
    Assert::AreEqual(L"Completed", betaHistory.status.c_str());
    Assert::IsTrue(betaHistory.summary.find(L"Completed library generation.") != std::wstring::npos);
    Assert::IsTrue(betaHistory.artifactSummary.find(L"7.1.4 file ready") != std::wstring::npos);
    Assert::IsTrue(betaHistory.artifactSummary.find(L"Binaural file ready") != std::wstring::npos);

    auto const& standaloneHistory = findHistory(L"Standalone Recovery Session");
    Assert::AreEqual(L"Failed", standaloneHistory.status.c_str());
    Assert::IsTrue(standaloneHistory.summary.find(L"app closed before it finished") != std::wstring::npos);

    auto const& gammaHistory = findHistory(L"Gamma Track");
    Assert::AreEqual(L"Failed", gammaHistory.status.c_str());
    Assert::IsTrue(gammaHistory.summary.find(L"app closed before it finished") != std::wstring::npos);

    auto const queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));
    auto const findQueue =
        [&](std::wstring_view title) -> Stereo2Spatial::LibraryQueueSnapshot const&
    {
        auto const match = std::find_if(
            queue.begin(),
            queue.end(),
            [title](Stereo2Spatial::LibraryQueueSnapshot const& item)
            {
                return item.title == title;
            });
        Assert::IsTrue(match != queue.end());
        return *match;
    };

    auto const& alphaQueue = findQueue(L"Alpha Track");
    Assert::AreEqual(L"Failed", alphaQueue.status.c_str());
    Assert::IsTrue(alphaQueue.canRetry);
    Assert::IsTrue(alphaQueue.canRemove);

    auto const& gammaQueue = findQueue(L"Gamma Track");
    Assert::AreEqual(L"Failed", gammaQueue.status.c_str());
    Assert::IsTrue(gammaQueue.canRetry);
    Assert::IsTrue(gammaQueue.canRemove);

    auto const alphaTrack = LoadLibraryTrack(stateRoot.wstring(), alphaTrackId);
    Assert::IsTrue(alphaTrack.has_value());
    Assert::AreEqual(L"Failed", alphaTrack->status.c_str());
    Assert::IsTrue(alphaTrack->canQueueGeneration);

    auto const betaTrack = LoadLibraryTrack(stateRoot.wstring(), betaTrackId);
    Assert::IsTrue(betaTrack.has_value());
    Assert::IsTrue(betaTrack->hasSpatial);
    Assert::IsTrue(betaTrack->hasBinaural);
    Assert::AreEqual(L"Spatial + Binaural", betaTrack->status.c_str());
    Assert::AreEqual(L"Ready", betaTrack->badgeText.c_str());

    auto const gammaTrack = LoadLibraryTrack(stateRoot.wstring(), gammaTrackId);
    Assert::IsTrue(gammaTrack.has_value());
    Assert::AreEqual(L"Failed", gammaTrack->status.c_str());
    Assert::IsTrue(gammaTrack->canQueueGeneration);

    auto const betaQueueSnapshot = LoadLibraryGenerationJob(stateRoot.wstring(), betaQueueJob->queueJobId);
    Assert::IsTrue(betaQueueSnapshot.has_value());
    Assert::IsTrue(betaQueueSnapshot->historyJobId == betaShellJobId);

    auto const gammaQueueSnapshot = LoadLibraryGenerationJob(stateRoot.wstring(), gammaQueueJob->queueJobId);
    Assert::IsTrue(gammaQueueSnapshot.has_value());
    Assert::IsTrue(gammaQueueSnapshot->historyJobId != 0);

    auto const secondSummary = RecoverInterruptedGenerationState(stateRoot.wstring());
    Assert::AreEqual(0, static_cast<int>(secondSummary.completedShellJobs));
    Assert::AreEqual(0, static_cast<int>(secondSummary.failedShellJobs));
    Assert::AreEqual(0, static_cast<int>(secondSummary.failedLibraryJobs));

    auto const historyAfterSecondRecovery = HistoryDb::LoadHistory(stateRoot.wstring());
    Assert::AreEqual(4, static_cast<int>(historyAfterSecondRecovery.size()));

    auto const queueAfterSecondRecovery = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queueAfterSecondRecovery.size()));

    RetryLibraryGenerationJob(stateRoot.wstring(), alphaQueue.queueJobId);
    auto const alphaRetrySnapshotBeforeStart = LoadLibraryGenerationJob(stateRoot.wstring(), alphaQueue.queueJobId);
    Assert::IsTrue(alphaRetrySnapshotBeforeStart.has_value());
    Assert::AreEqual(static_cast<int64_t>(0), alphaRetrySnapshotBeforeStart->historyJobId);
    auto const alphaRetryJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(alphaRetryJob.has_value());
    Assert::AreEqual(alphaQueue.queueJobId, alphaRetryJob->queueJobId);
    Assert::IsTrue(alphaRetryJob->queueAttempt > alphaQueueJob->queueAttempt);

    auto const retrySummary = RecoverInterruptedGenerationState(stateRoot.wstring());
    Assert::AreEqual(0, static_cast<int>(retrySummary.completedShellJobs));
    Assert::AreEqual(1, static_cast<int>(retrySummary.failedShellJobs));
    Assert::AreEqual(1, static_cast<int>(retrySummary.failedLibraryJobs));

    auto const historyAfterRetryRecovery = HistoryDb::LoadHistory(stateRoot.wstring());
    Assert::AreEqual(5, static_cast<int>(historyAfterRetryRecovery.size()));
    auto failedAlphaCount = 0;
    for (auto const& entry : historyAfterRetryRecovery)
    {
        if (entry.title == L"Alpha Track" || entry.title == L"Alpha Recovery Session")
        {
            ++failedAlphaCount;
        }
    }
    Assert::AreEqual(2, failedAlphaCount);

    auto const alphaRetrySnapshotAfterRecovery = LoadLibraryGenerationJob(stateRoot.wstring(), alphaQueue.queueJobId);
    Assert::IsTrue(alphaRetrySnapshotAfterRecovery.has_value());
    Assert::IsTrue(alphaRetrySnapshotAfterRecovery->historyJobId != 0);
    Assert::IsTrue(alphaRetrySnapshotAfterRecovery->historyJobId != alphaShellJobId);
}
}
;
}
