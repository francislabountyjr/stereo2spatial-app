#include "TestSupport.h"

#include "ShellStateDatabase.h"
#include "App/State/StateRootIsolation.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>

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

Stereo2Spatial::PreparedGenerationJob MakePreparedJob(fs::path const& stateRoot, std::wstring_view sessionName)
{
    Stereo2Spatial::PreparedGenerationJob job;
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
TEST_CLASS(ShellStateDatabaseTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(HistoryOnlyReturnsTerminalJobs)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(HistoryPagingReturnsStableChronologicalOrder)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(HistoryEntriesCanBeRemovedWithoutTouchingActiveJobs)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(WriteOperationsSurfaceExplicitStateRootContentionErrors)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(EnsureShellStateDatabaseMigratesLegacySchemaAndRecordsVersion)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(HistoryPersistsInferenceSettingsForCompletedJobs)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(DirectBinauralHistorySurfacesItsArtifactWithoutSpatialOutput)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(UnversionedCurrentSchemaStillNormalizesLegacyReadyStatus)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                        TEST_METHOD(HistoryOnlyReturnsTerminalJobs){
                                                                                                            TemporaryDirectory temp(L"shell_history");
auto const stateRoot = temp.Path();

EnsureShellStateDatabase(stateRoot.wstring());

auto preparedJob = MakePreparedJob(stateRoot, L"Prepared Session");
auto const preparedId = InsertPreparedGenerationJob(stateRoot.wstring(), preparedJob);

auto runningJob = MakePreparedJob(stateRoot, L"Running Session");
auto const runningId = InsertPreparedGenerationJob(stateRoot.wstring(), runningJob);
MarkGenerationJobRunning(stateRoot.wstring(), runningId, L"Running inference.");

auto completedJob = MakePreparedJob(stateRoot, L"Completed Session");
auto const completedId = InsertPreparedGenerationJob(stateRoot.wstring(), completedJob);
MarkGenerationJobRunning(stateRoot.wstring(), completedId, L"Preparing model execution.");
EnsureFile(fs::path(completedJob.outputRoot) / L"spatial_714.wav");
EnsureFile(fs::path(completedJob.outputRoot) / L"binaural.wav");

GenerationJobExecutionUpdate completedUpdate;
completedUpdate.statusDetail = L"Completed generation and saved output files.";
completedUpdate.spatialArtifactPath = (fs::path(completedJob.outputRoot) / L"spatial_714.wav").wstring();
completedUpdate.binauralArtifactPath = (fs::path(completedJob.outputRoot) / L"binaural.wav").wstring();
completedUpdate.outputSampleRate = 48000;
completedUpdate.outputChannelCount = 10;
completedUpdate.outputDurationSeconds = 12.5;
CompleteGenerationJobCompleted(stateRoot.wstring(), completedId, completedUpdate);

auto failedJob = MakePreparedJob(stateRoot, L"Failed Session");
auto const failedId = InsertPreparedGenerationJob(stateRoot.wstring(), failedJob);
FailGenerationJob(stateRoot.wstring(), failedId, L"Model weights are missing.");

auto const history = LoadGenerationJobHistory(stateRoot.wstring());
Assert::AreEqual(2, static_cast<int>(history.size()));

Assert::AreEqual(L"Failed Session", history[0].title.c_str());
Assert::AreEqual(L"Failed", history[0].status.c_str());
Assert::IsTrue(history[0].summary.find(L"Model weights are missing.") != std::wstring::npos);
Assert::AreEqual(failedJob.outputRoot.c_str(), history[0].pathText.c_str());

Assert::AreEqual(L"Completed Session", history[1].title.c_str());
Assert::AreEqual(L"Completed", history[1].status.c_str());
Assert::IsTrue(history[1].summary.find(L"Completed generation and saved output files.") != std::wstring::npos);
Assert::IsTrue(history[1].artifactSummary.find(L"7.1.4 file ready at 48000 Hz") != std::wstring::npos);
Assert::IsTrue(history[1].artifactSummary.find(L"Binaural file ready") != std::wstring::npos);
Assert::AreEqual(completedJob.outputRoot.c_str(), history[1].pathText.c_str());

auto const terminalTitles =
    std::vector<std::wstring>{history[0].title, history[1].title};
Assert::IsTrue(
    std::find(terminalTitles.begin(), terminalTitles.end(), preparedJob.sessionName) == terminalTitles.end());
Assert::IsTrue(
    std::find(terminalTitles.begin(), terminalTitles.end(), runningJob.sessionName) == terminalTitles.end());
Assert::IsTrue(preparedId > 0);
Assert::IsTrue(runningId > 0);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(HistoryPagingReturnsStableChronologicalOrder)
{
    TemporaryDirectory temp(L"shell_history_pages");
    auto const stateRoot = temp.Path();

    EnsureShellStateDatabase(stateRoot.wstring());

    auto failJob =
        [&](std::wstring_view const sessionName)
    {
        auto job = MakePreparedJob(stateRoot, sessionName);
        auto const jobId = InsertPreparedGenerationJob(stateRoot.wstring(), job);
        FailGenerationJob(stateRoot.wstring(), jobId, L"Terminal failure.");
        return job;
    };

    failJob(L"alpha-session");
    failJob(L"delta-session");
    failJob(L"beta-session");
    failJob(L"Alpha-session");

    auto const totalCount = CountGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(4, static_cast<int>(totalCount));

    auto const fullHistory = LoadGenerationJobHistory(stateRoot.wstring());
    auto const firstPage = LoadGenerationJobHistoryPage(stateRoot.wstring(), 0, 2);
    auto const secondPage = LoadGenerationJobHistoryPage(stateRoot.wstring(), 2, 2);

    Assert::AreEqual(4, static_cast<int>(fullHistory.size()));
    Assert::AreEqual(2, static_cast<int>(firstPage.size()));
    Assert::AreEqual(2, static_cast<int>(secondPage.size()));

    Assert::AreEqual(L"Alpha-session", fullHistory[0].title.c_str());
    Assert::AreEqual(L"beta-session", fullHistory[1].title.c_str());
    Assert::AreEqual(L"delta-session", fullHistory[2].title.c_str());
    Assert::AreEqual(L"alpha-session", fullHistory[3].title.c_str());

    Assert::AreEqual(fullHistory[0].title.c_str(), firstPage[0].title.c_str());
    Assert::AreEqual(fullHistory[1].title.c_str(), firstPage[1].title.c_str());
    Assert::AreEqual(fullHistory[2].title.c_str(), secondPage[0].title.c_str());
    Assert::AreEqual(fullHistory[3].title.c_str(), secondPage[1].title.c_str());
}

TEST_METHOD(HistoryPersistsInferenceSettingsForCompletedJobs)
{
    TemporaryDirectory temp(L"shell_history_inference");
    auto const stateRoot = temp.Path();

    EnsureShellStateDatabase(stateRoot.wstring());

    auto completedJob = MakePreparedJob(stateRoot, L"Completed With Parameters");
    completedJob.inferenceSolver = L"unipc";
    completedJob.inferenceSolverSteps = 27;
    completedJob.samplingOrder = L"window_major";
    completedJob.mixStyle = std::vector<float>{0.1F, 0.4F, 0.9F};
    completedJob.mixStyleLabel = L"Wide studio";
    completedJob.generationSeed = 4242;

    auto const completedId = InsertPreparedGenerationJob(stateRoot.wstring(), completedJob);
    MarkGenerationJobRunning(stateRoot.wstring(), completedId, L"Preparing model execution.");
    EnsureFile(fs::path(completedJob.outputRoot) / L"spatial_714.wav");

    GenerationJobExecutionUpdate completedUpdate;
    completedUpdate.statusDetail = L"Completed generation and saved output files.";
    completedUpdate.spatialArtifactPath = (fs::path(completedJob.outputRoot) / L"spatial_714.wav").wstring();
    CompleteGenerationJobCompleted(stateRoot.wstring(), completedId, completedUpdate);

    auto const history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(history.size()));
    Assert::AreEqual(
        L"Sampler: UniPC | Steps: 27 | Section by section | Variation seed: 4242 | Sound style: Wide studio",
        history.front().inferenceSummary.c_str());
    Assert::IsTrue(history.front().mixStyle.has_value());
    Assert::IsTrue(*history.front().mixStyle == std::vector<float>({0.1F, 0.4F, 0.9F}));
    Assert::AreEqual(L"Wide studio", history.front().mixStyleLabel.c_str());
}

TEST_METHOD(DirectBinauralHistorySurfacesItsArtifactWithoutSpatialOutput)
{
    TemporaryDirectory temp(L"shell_history_direct_binaural");
    auto const stateRoot = temp.Path();
    EnsureShellStateDatabase(stateRoot.wstring());

    auto job = MakePreparedJob(stateRoot, L"Direct Binaural");
    auto const jobId = InsertPreparedGenerationJob(stateRoot.wstring(), job);
    MarkGenerationJobRunning(stateRoot.wstring(), jobId, L"Running direct-binaural inference.");

    auto const binauralPath = fs::path(job.outputRoot) / L"binaural.wav";
    EnsureFile(binauralPath);
    GenerationJobExecutionUpdate update;
    update.statusDetail = L"Completed direct-binaural generation.";
    update.binauralArtifactPath = binauralPath.wstring();
    update.outputSampleRate = 48000;
    update.outputChannelCount = 2;
    update.outputDurationSeconds = 1.5;
    CompleteGenerationJobCompleted(stateRoot.wstring(), jobId, update);

    auto const history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(history.size()));
    Assert::IsTrue(
        history.front().artifactSummary.find(
            L"Binaural file ready at 48000 Hz | 2 ch | 1.5 s") != std::wstring::npos);
    Assert::IsTrue(history.front().artifactSummary.find(L"7.1.4") == std::wstring::npos);
}

TEST_METHOD(UnversionedCurrentSchemaStillNormalizesLegacyReadyStatus)
{
    TemporaryDirectory temp(L"shell_unversioned_current_schema");
    auto const stateRoot = temp.Path();
    EnsureShellStateDatabase(stateRoot.wstring());

    auto const job = MakePreparedJob(stateRoot, L"Unversioned Ready Session");
    (void)InsertPreparedGenerationJob(stateRoot.wstring(), job);
    {
        auto db = OpenRawDatabase(stateRoot);
        ExecuteRawSql(db.get(), "UPDATE generation_jobs SET status = 'Ready';");
        ExecuteRawSql(
            db.get(),
            "DELETE FROM schema_versions WHERE component = 'shell_generation_jobs';");
    }

    EnsureShellStateDatabase(stateRoot.wstring());
    auto const history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(history.size()));
    Assert::AreEqual(L"Completed", history.front().status.c_str());
}

TEST_METHOD(HistoryEntriesCanBeRemovedWithoutTouchingActiveJobs)
{
    TemporaryDirectory temp(L"shell_history_remove");
    auto const stateRoot = temp.Path();

    EnsureShellStateDatabase(stateRoot.wstring());

    auto runningJob = MakePreparedJob(stateRoot, L"Still Running");
    auto const runningId = InsertPreparedGenerationJob(stateRoot.wstring(), runningJob);
    MarkGenerationJobRunning(stateRoot.wstring(), runningId, L"Running inference.");

    auto completedJob = MakePreparedJob(stateRoot, L"Completed Session");
    auto const completedId = InsertPreparedGenerationJob(stateRoot.wstring(), completedJob);
    MarkGenerationJobRunning(stateRoot.wstring(), completedId, L"Preparing model execution.");
    EnsureFile(fs::path(completedJob.outputRoot) / L"spatial_714.wav");
    GenerationJobExecutionUpdate completedUpdate;
    completedUpdate.statusDetail = L"Completed generation and saved output files.";
    completedUpdate.spatialArtifactPath = (fs::path(completedJob.outputRoot) / L"spatial_714.wav").wstring();
    CompleteGenerationJobCompleted(stateRoot.wstring(), completedId, completedUpdate);

    auto failedJob = MakePreparedJob(stateRoot, L"Failed Session");
    auto const failedId = InsertPreparedGenerationJob(stateRoot.wstring(), failedJob);
    FailGenerationJob(stateRoot.wstring(), failedId, L"Terminal failure.");

    auto history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(2, static_cast<int>(history.size()));
    Assert::IsTrue(history[0].jobId != 0);
    Assert::IsTrue(history[1].jobId != 0);

    auto const removedOne = DeleteGenerationJobHistoryEntry(stateRoot.wstring(), history[0].jobId);
    Assert::IsTrue(removedOne);

    history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(history.size()));
    Assert::AreEqual(static_cast<size_t>(1), CountGenerationJobHistory(stateRoot.wstring()));

    auto const removedCount = ClearGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(static_cast<size_t>(1), removedCount);
    Assert::AreEqual(static_cast<size_t>(0), CountGenerationJobHistory(stateRoot.wstring()));

    auto const activeJobs = LoadActiveGenerationJobs(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(activeJobs.size()));
    Assert::AreEqual(L"Still Running", activeJobs[0].title.c_str());
}

TEST_METHOD(WriteOperationsSurfaceExplicitStateRootContentionErrors)
{
    TemporaryDirectory temp(L"shell_state_root_contention");
    auto const stateRoot = temp.Path();

    EnsureShellStateDatabase(stateRoot.wstring());
    auto lockedDb = OpenRawDatabase(stateRoot);
    ExecuteRawSql(lockedDb.get(), "BEGIN IMMEDIATE TRANSACTION;");

    std::wstring message;
    try
    {
        try
        {
            auto const job = MakePreparedJob(stateRoot, L"Locked Session");
            (void)InsertPreparedGenerationJob(stateRoot.wstring(), job);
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

TEST_METHOD(EnsureShellStateDatabaseMigratesLegacySchemaAndRecordsVersion)
{
    TemporaryDirectory temp(L"shell_schema_migration");
    auto const stateRoot = temp.Path();

    {
        auto db = OpenRawDatabase(stateRoot);
        ExecuteRawSql(
            db.get(),
            "CREATE TABLE generation_jobs ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "created_at_ms INTEGER NOT NULL,"
            "updated_at_ms INTEGER NOT NULL,"
            "session_name TEXT NOT NULL,"
            "input_title TEXT NOT NULL,"
            "input_path TEXT NOT NULL,"
            "model_title TEXT NOT NULL,"
            "model_path TEXT NOT NULL,"
            "output_root TEXT NOT NULL,"
            "status TEXT NOT NULL"
            ");");
        ExecuteRawSql(
            db.get(),
            "INSERT INTO generation_jobs ("
            "created_at_ms, updated_at_ms, session_name, input_title, input_path, model_title, model_path, output_root, status"
            ") VALUES (1, 1, 'Legacy Ready Session', 'Input Track', 'input.wav', 'Production Bundle', 'bundle', 'outputs/legacy', 'Ready');");
    }

    EnsureShellStateDatabase(stateRoot.wstring());

    auto migratedDb = OpenRawDatabase(stateRoot);
    auto const schemaVersion = LoadSchemaVersion(migratedDb.get(), "shell_generation_jobs");
    Assert::IsTrue(schemaVersion.has_value());
    Assert::AreEqual(8, *schemaVersion);
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "hrtf_title"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "hrtf_path"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "queue_job_id"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "queue_attempt"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "started_at_ms"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "finished_at_ms"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "status_detail"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "error_text"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "input_preview_path"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "input_sample_rate"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "input_channel_count"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "input_frame_count"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "input_duration_seconds"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "spatial_artifact_path"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "binaural_artifact_path"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "warning_summary"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "output_sample_rate"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "output_channel_count"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "output_frame_count"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "output_duration_seconds"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "model_provenance_kind"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "model_provenance_value"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "inference_solver"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "inference_solver_steps"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "generation_seed"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "sampling_order"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "mix_style_values"));
    Assert::IsTrue(TableHasColumn(migratedDb.get(), "generation_jobs", "mix_style_label"));

    auto const history = LoadGenerationJobHistory(stateRoot.wstring());
    Assert::AreEqual(1, static_cast<int>(history.size()));
    Assert::AreEqual(L"Legacy Ready Session", history.front().title.c_str());
    Assert::AreEqual(L"Completed", history.front().status.c_str());
    Assert::IsTrue(
        history.front().summary.find(L"Completed generation and saved output files.") != std::wstring::npos);
    Assert::IsFalse(history.front().mixStyle.has_value());
    Assert::IsTrue(history.front().mixStyleLabel.empty());
}
}
;
}
