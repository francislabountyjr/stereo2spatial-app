#include "TestSupport.h"

#include "LibraryStateDatabase.h"
#include "App/State/StateRootIsolation.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>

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

bool TableHasColumn(sqlite3* db, char const* tableName, std::string_view columnName)
{
    sqlite3_stmt* rawStatement = nullptr;
    auto const sql = "PRAGMA table_info(" + std::string(tableName) + ");";
    auto const prepareResult = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStatement, nullptr);
    if (prepareResult != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement(rawStatement, sqlite3_finalize);
    while (sqlite3_step(statement.get()) == SQLITE_ROW)
    {
        auto const* existingName = reinterpret_cast<char const*>(sqlite3_column_text(statement.get(), 1));
        if (existingName != nullptr && columnName == existingName)
        {
            return true;
        }
    }

    return false;
}

std::optional<int> LoadSchemaVersion(sqlite3* db, char const* component)
{
    sqlite3_stmt* rawStatement = nullptr;
    auto const prepareResult = sqlite3_prepare_v2(
        db,
        "SELECT version FROM schema_versions WHERE component = ?;",
        -1,
        &rawStatement,
        nullptr);
    if (prepareResult != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement(rawStatement, sqlite3_finalize);
    if (sqlite3_bind_text(statement.get(), 1, component, -1, SQLITE_TRANSIENT) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    if (sqlite3_step(statement.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    return sqlite3_column_int(statement.get(), 0);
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
TEST_CLASS(LibraryStateDatabaseTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(CompletedLibraryJobsLeaveQueueAndMarkTrackReady)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(LibraryTrackSummaryUsesCanonical714ChannelLabel)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                BEGIN_TEST_METHOD_ATTRIBUTE(LibraryScanFailuresAreRecordedSurfacedAndCleared)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(WriteOperationsSurfaceExplicitStateRootContentionErrors)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(EnsureLibraryStateDatabaseMigratesLegacySchemaAndRecordsVersion)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(CompletedLibraryJobsLeaveQueueAndMarkTrackReady){
                                                                        TemporaryDirectory temp(L"library_queue");
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";

fs::create_directories(stateRoot);
auto const tracks = SeedLibraryWithTracks(
    stateRoot,
    musicRoot,
    {L"Queued Track"});
Assert::AreEqual(1, static_cast<int>(tracks.size()));
Assert::AreEqual(L"Queued Track", tracks[0].title.c_str());
Assert::IsTrue(tracks[0].canQueueGeneration);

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
    std::vector<float>{0.25F, 0.5F, 0.75F},
    L"Balanced");

auto queue = LoadLibraryGenerationQueue(stateRoot.wstring());
Assert::AreEqual(1, static_cast<int>(queue.size()));
Assert::AreEqual(L"Queued", queue[0].status.c_str());

auto const runningJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
Assert::IsTrue(runningJob.has_value());
Assert::AreEqual(tracks[0].trackId, runningJob->trackId);
Assert::AreEqual(L"Queued Track", runningJob->title.c_str());
Assert::AreEqual(static_cast<int64_t>(9001), runningJob->generationSeed);
Assert::AreEqual(L"window_major", runningJob->samplingOrder.c_str());
Assert::IsTrue(runningJob->mixStyle.has_value());
Assert::IsTrue(*runningJob->mixStyle == std::vector<float>({0.25F, 0.5F, 0.75F}));
Assert::AreEqual(L"Balanced", runningJob->mixStyleLabel.c_str());

queue = LoadLibraryGenerationQueue(stateRoot.wstring());
Assert::AreEqual(1, static_cast<int>(queue.size()));
Assert::AreEqual(L"Running", queue[0].status.c_str());

auto const outputRoot = fs::path(runningJob->outputRoot);
auto const spatialPath = outputRoot / L"spatial_714.wav";
auto const binauralPath = outputRoot / L"binaural.wav";
EnsureFile(spatialPath);
EnsureFile(binauralPath);

GenerationJobExecutionUpdate update;
update.statusDetail = L"Completed library generation.";
update.spatialArtifactPath = spatialPath.wstring();
update.binauralArtifactPath = binauralPath.wstring();
CompleteLibraryGenerationJob(stateRoot.wstring(), runningJob->queueJobId, runningJob->trackId, update);

queue = LoadLibraryGenerationQueue(stateRoot.wstring());
Assert::AreEqual(0, static_cast<int>(queue.size()));

auto const refreshedTrack = LoadLibraryTrack(stateRoot.wstring(), tracks[0].trackId);
Assert::IsTrue(refreshedTrack.has_value());
Assert::IsTrue(refreshedTrack->hasSpatial);
Assert::IsTrue(refreshedTrack->hasBinaural);
Assert::AreEqual(L"Spatial + Binaural", refreshedTrack->status.c_str());
Assert::AreEqual(L"Ready", refreshedTrack->badgeText.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LibraryTrackSummaryUsesCanonical714ChannelLabel)
{
    TemporaryDirectory temp(L"library_channel_summary");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Height Bed Track"});
    Assert::AreEqual(1, static_cast<int>(tracks.size()));

    auto db = OpenRawDatabase(stateRoot);
    ExecuteRawSql(
        db.get(),
        "UPDATE library_tracks SET channel_count = 12;");

    auto const refreshedTrack = LoadLibraryTrack(stateRoot.wstring(), tracks[0].trackId);
    Assert::IsTrue(refreshedTrack.has_value());
    Assert::IsTrue(refreshedTrack->summary.find(L"7.1.4") != std::wstring::npos);
    Assert::IsTrue(refreshedTrack->summary.find(L"12 ch") == std::wstring::npos);
}

TEST_METHOD(LibraryScanFailuresAreRecordedSurfacedAndCleared)
{
    TemporaryDirectory temp(L"library_scan_failures");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const albumRoot = musicRoot / L"Album";
    auto const healthyPath = albumRoot / L"Healthy Track.wav";
    auto const brokenPath = albumRoot / L"Broken Track.wav";

    fs::create_directories(stateRoot);
    EnsureStereoPcm16WaveFile(healthyPath);
    EnsureFile(brokenPath, "probe-fail");

    EnsureLibraryStateDatabase(stateRoot.wstring());
    AddLibraryRoot(stateRoot.wstring(), musicRoot.wstring());

    auto tracks = LoadLibraryTracks(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(tracks.size()));
    Assert::AreEqual(L"Healthy Track", tracks[0].title.c_str());
    Assert::IsTrue(tracks[0].canQueueGeneration);

    auto failures = LoadLibraryScanFailures(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(failures.size()));
    Assert::IsTrue(failures[0].sourcePath.find(L"Broken Track.wav") != std::wstring::npos);
    Assert::IsTrue(failures[0].errorText.find(L"Intentional test probe failure.") != std::wstring::npos);
    Assert::AreEqual(static_cast<size_t>(1), CountLibraryScanFailures(stateRoot.wstring()));

    auto roots = LoadLibraryRoots(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(roots.size()));
    Assert::IsTrue(roots[0].summary.find(L"1 source issue(s)") != std::wstring::npos);

    EnsureFile(healthyPath, "probe-fail");
    RescanLibraryRoots(stateRoot.wstring());

    tracks = LoadLibraryTracks(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(tracks.size()));
    Assert::AreEqual(L"Healthy Track", tracks[0].title.c_str());
    Assert::IsFalse(tracks[0].canQueueGeneration);
    Assert::AreEqual(L"Source issue", tracks[0].badgeText.c_str());
    Assert::AreEqual(L"Unavailable", tracks[0].queueActionLabel.c_str());
    Assert::IsTrue(tracks[0].summary.find(L"Source issue: Intentional test probe failure.") != std::wstring::npos);
    Assert::AreEqual(static_cast<size_t>(2), CountLibraryScanFailures(stateRoot.wstring()));

    EnsureStereoPcm16WaveFile(healthyPath);
    EnsureStereoPcm16WaveFile(brokenPath);
    RescanLibraryRoots(stateRoot.wstring());

    tracks = LoadLibraryTracks(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(tracks.size()));
    auto const healthyTrack = std::find_if(
        tracks.begin(),
        tracks.end(),
        [](Stereo2Spatial::LibraryTrackSnapshot const& track)
        {
            return track.title == L"Healthy Track";
        });
    Assert::IsTrue(healthyTrack != tracks.end());
    Assert::IsTrue(healthyTrack->canQueueGeneration);
    Assert::IsTrue(healthyTrack->summary.find(L"Source issue:") == std::wstring::npos);
    Assert::AreEqual(static_cast<size_t>(0), CountLibraryScanFailures(stateRoot.wstring()));
}

TEST_METHOD(WriteOperationsSurfaceExplicitStateRootContentionErrors)
{
    TemporaryDirectory temp(L"library_state_root_contention");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    fs::create_directories(musicRoot);
    EnsureLibraryStateDatabase(stateRoot.wstring());

    auto lockedDb = OpenRawDatabase(stateRoot);
    ExecuteRawSql(lockedDb.get(), "BEGIN IMMEDIATE TRANSACTION;");

    std::wstring message;
    try
    {
        try
        {
            AddLibraryRoot(stateRoot.wstring(), musicRoot.wstring());
            Assert::Fail(L"Expected a state-root contention failure.");
        }
        catch (std::runtime_error const& error)
        {
            auto const detail = winrt::to_hstring(error.what());
            message.assign(detail.c_str(), detail.size());
        }
    }
    catch (...)
    {
        ExecuteRawSql(lockedDb.get(), "ROLLBACK;");
        throw;
    }

    ExecuteRawSql(lockedDb.get(), "ROLLBACK;");
    Assert::IsTrue(
        message.find(::Stereo2Spatial::StateRootContentionErrorMessage()) != std::wstring::npos,
        L"Expected an explicit same-state-root contention error.");
}

TEST_METHOD(EnsureLibraryStateDatabaseMigratesLegacySchemaAndRecordsVersion)
{
    TemporaryDirectory temp(L"library_schema_migration");
    auto const stateRoot = temp.Path() / L"state";
    fs::create_directories(stateRoot);

    {
        auto db = OpenRawDatabase(stateRoot);
        ExecuteRawSql(
            db.get(),
            "CREATE TABLE library_roots ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "root_path TEXT NOT NULL UNIQUE,"
            "added_at_ms INTEGER NOT NULL"
            ");");
        ExecuteRawSql(
            db.get(),
            "CREATE TABLE library_tracks ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "root_id INTEGER NOT NULL REFERENCES library_roots(id) ON DELETE CASCADE,"
            "source_path TEXT NOT NULL UNIQUE,"
            "relative_path TEXT NOT NULL,"
            "output_root TEXT NOT NULL,"
            "title TEXT NOT NULL,"
            "extension TEXT NOT NULL,"
            "duration_ms INTEGER NOT NULL,"
            "channel_count INTEGER NOT NULL,"
            "sample_rate INTEGER NOT NULL,"
            "generation_eligible INTEGER NOT NULL DEFAULT 0,"
            "spatial_path TEXT NOT NULL DEFAULT '',"
            "binaural_path TEXT NOT NULL DEFAULT '',"
            "has_spatial INTEGER NOT NULL DEFAULT 0,"
            "has_binaural INTEGER NOT NULL DEFAULT 0,"
            "generation_state TEXT NOT NULL DEFAULT 'idle',"
            "last_error TEXT NOT NULL DEFAULT '',"
            "source_mtime_ms INTEGER NOT NULL DEFAULT 0,"
            "source_size_bytes INTEGER NOT NULL DEFAULT 0,"
            "updated_at_ms INTEGER NOT NULL"
            ");");
        ExecuteRawSql(
            db.get(),
            "CREATE TABLE library_generation_queue ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "track_id INTEGER NOT NULL REFERENCES library_tracks(id) ON DELETE CASCADE,"
            "model_title TEXT NOT NULL,"
            "model_path TEXT NOT NULL,"
            "hrtf_title TEXT NOT NULL DEFAULT '',"
            "hrtf_path TEXT NOT NULL DEFAULT '',"
            "output_root TEXT NOT NULL,"
            "status TEXT NOT NULL,"
            "status_detail TEXT NOT NULL DEFAULT '',"
            "error_text TEXT NOT NULL DEFAULT '',"
            "created_at_ms INTEGER NOT NULL,"
            "started_at_ms INTEGER,"
            "finished_at_ms INTEGER"
            ");");
        ExecuteRawSql(
            db.get(),
            "CREATE TABLE library_scan_failures ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "root_id INTEGER NOT NULL REFERENCES library_roots(id) ON DELETE CASCADE,"
            "source_path TEXT NOT NULL UNIQUE,"
            "error_text TEXT NOT NULL,"
            "updated_at_ms INTEGER NOT NULL"
            ");");
    }

    EnsureLibraryStateDatabase(stateRoot.wstring());

    auto migratedDb = OpenRawDatabase(stateRoot);
    auto const schemaVersion = LoadSchemaVersion(migratedDb.get(), "library_state");
    Assert::IsTrue(schemaVersion.has_value());
    Assert::AreEqual(8, *schemaVersion);
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_tracks", "artist"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_tracks", "album_title"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_tracks", "album_artist"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_tracks", "track_number"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "inference_solver"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "inference_solver_steps"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "generation_seed"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "sampling_order"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "mix_style_values"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "mix_style_label"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "sort_order"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "attempt_number"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "history_job_id"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "cancel_requested"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "model_provenance_kind"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_generation_queue", "model_provenance_value"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_scan_failures", "source_mtime_ms"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_scan_failures", "source_size_bytes"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_track_search_cache", "normalized_text"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_track_search_cache", "updated_at_ms"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "library_track_search_grams", "gram"));
}

BEGIN_TEST_METHOD_ATTRIBUTE(PrioritizeRetryCancelAndRemoveQueueItemsPreserveExpectedState)
TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
END_TEST_METHOD_ATTRIBUTE()

BEGIN_TEST_METHOD_ATTRIBUTE(RemovingLibraryRootsDropsTrackedStateAndBlocksRunningJobs)
TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
END_TEST_METHOD_ATTRIBUTE()

TEST_METHOD(PrioritizeRetryCancelAndRemoveQueueItemsPreserveExpectedState)
{
    TemporaryDirectory temp(L"library_queue_actions");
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

    EnqueueLibraryTrackGeneration(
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
    EnqueueLibraryTrackGeneration(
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

    auto queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));
    Assert::AreEqual(L"First Track", queue[0].title.c_str());
    Assert::IsFalse(queue[0].canPrioritize);
    Assert::AreEqual(L"Second Track", queue[1].title.c_str());
    Assert::IsTrue(queue[1].canPrioritize);

    PrioritizeLibraryGenerationJob(stateRoot.wstring(), queue[1].queueJobId);

    auto const runningJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(runningJob.has_value());
    Assert::AreEqual(L"Second Track", runningJob->title.c_str());

    FailLibraryGenerationJob(
        stateRoot.wstring(),
        runningJob->queueJobId,
        runningJob->trackId,
        L"Intentional test failure.");

    queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));
    Assert::AreEqual(L"First Track", queue[0].title.c_str());
    Assert::AreEqual(L"Queued", queue[0].status.c_str());
    Assert::AreEqual(L"Second Track", queue[1].title.c_str());
    Assert::AreEqual(L"Failed", queue[1].status.c_str());
    Assert::IsTrue(queue[1].canRetry);
    Assert::IsTrue(queue[1].canRemove);

    auto failedTrack = LoadLibraryTrack(stateRoot.wstring(), secondTrackId);
    Assert::IsTrue(failedTrack.has_value());
    Assert::AreEqual(L"Failed", failedTrack->status.c_str());

    RetryLibraryGenerationJob(stateRoot.wstring(), queue[1].queueJobId);

    queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));
    Assert::AreEqual(L"First Track", queue[0].title.c_str());
    Assert::AreEqual(L"Second Track", queue[1].title.c_str());
    Assert::AreEqual(L"Queued", queue[1].status.c_str());

    CancelLibraryGenerationJob(stateRoot.wstring(), queue[1].queueJobId);

    queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(queue.size()));
    Assert::AreEqual(L"First Track", queue[0].title.c_str());
    Assert::AreEqual(L"Queued", queue[0].status.c_str());
    Assert::AreEqual(L"Second Track", queue[1].title.c_str());
    Assert::AreEqual(L"Cancelled", queue[1].status.c_str());
    Assert::IsTrue(queue[1].canRetry);
    Assert::IsTrue(queue[1].canRemove);
    Assert::IsFalse(queue[1].canCancel);

    auto cancelledTrack = LoadLibraryTrack(stateRoot.wstring(), secondTrackId);
    Assert::IsTrue(cancelledTrack.has_value());
    Assert::AreEqual(L"Source Only", cancelledTrack->status.c_str());
    Assert::IsTrue(cancelledTrack->canQueueGeneration);

    RemoveLibraryGenerationJob(stateRoot.wstring(), queue[1].queueJobId);

    queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(queue.size()));
    Assert::AreEqual(L"First Track", queue[0].title.c_str());
}

TEST_METHOD(RemovingLibraryRootsDropsTrackedStateAndBlocksRunningJobs)
{
    TemporaryDirectory temp(L"library_remove_root");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const archiveRoot = temp.Path() / L"archive";

    fs::create_directories(stateRoot);
    auto const musicTracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Keep Me Logged"});
    auto const archiveTracks = SeedLibraryWithTracks(
        stateRoot,
        archiveRoot,
        {L"Running Track"});

    Assert::AreEqual(1, static_cast<int>(musicTracks.size()));
    Assert::AreEqual(2, static_cast<int>(archiveTracks.size()));

    auto const archiveTrack = std::find_if(
        archiveTracks.begin(),
        archiveTracks.end(),
        [](LibraryTrackSnapshot const& track)
        {
            return track.title == L"Running Track";
        });
    Assert::IsTrue(archiveTrack != archiveTracks.end());

    EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        musicTracks[0].trackId,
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

    auto removed = RemoveLibraryRoot(stateRoot.wstring(), musicRoot.wstring());
    Assert::AreEqual(L"music", removed.displayName.c_str());
    Assert::AreEqual(static_cast<size_t>(1), removed.removedTrackCount);
    Assert::AreEqual(static_cast<size_t>(1), removed.removedQueueJobCount);

    auto roots = LoadLibraryRoots(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(roots.size()));
    Assert::AreEqual(L"archive", roots[0].title.c_str());

    auto tracks = LoadLibraryTracks(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(tracks.size()));
    Assert::AreEqual(L"Running Track", tracks[0].title.c_str());

    auto queue = LoadLibraryGenerationQueue(stateRoot.wstring());
    Assert::AreEqual(0, static_cast<int>(queue.size()));

    EnqueueLibraryTrackGeneration(
        stateRoot.wstring(),
        archiveTrack->trackId,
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
    auto const runningJob = TakeNextQueuedLibraryGenerationJob(stateRoot.wstring());
    Assert::IsTrue(runningJob.has_value());

    auto threw = false;
    try
    {
        (void)RemoveLibraryRoot(stateRoot.wstring(), archiveRoot.wstring());
    }
    catch (std::exception const&)
    {
        threw = true;
    }

    Assert::IsTrue(threw, L"Removing a root with running generation should be blocked.");
}
}
;
}
