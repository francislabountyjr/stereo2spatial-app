#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "MixStyleValueSerialization.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
namespace LibraryDb = Stereo2Spatial::Detail::LibraryStateDatabase;

using LibraryDb::BindText;
using LibraryDb::ColumnText;
using LibraryDb::CurrentTimeMs;
using LibraryDb::ExecuteImmediateTransaction;
using LibraryDb::OpenDatabase;
using LibraryDb::Prepare;
using LibraryDb::RebuildLibraryTrackSearchEntry;
using LibraryDb::StepDone;
} // namespace

namespace Stereo2Spatial
{
std::optional<LibraryGenerationJobSnapshot> LoadLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        return std::nullopt;
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT q.id, q.track_id, t.title, t.source_path, q.model_title, q.model_path, q.model_provenance_kind, q.model_provenance_value, q.hrtf_title, q.hrtf_path, q.output_root, "
        "q.attempt_number, q.history_job_id, q.status, q.status_detail, q.error_text, q.cancel_requested, "
        "t.spatial_path, t.binaural_path "
        "FROM library_generation_queue q "
        "JOIN library_tracks t ON t.id = q.track_id "
        "WHERE q.id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    LibraryGenerationJobSnapshot job;
    job.queueJobId = sqlite3_column_int64(query.get(), 0);
    job.trackId = sqlite3_column_int64(query.get(), 1);
    job.title = ColumnText(query.get(), 2);
    job.sourcePath = ColumnText(query.get(), 3);
    job.modelTitle = ColumnText(query.get(), 4);
    job.modelPath = ColumnText(query.get(), 5);
    job.modelProvenanceKind = ColumnText(query.get(), 6);
    job.modelProvenanceValue = ColumnText(query.get(), 7);
    job.hrtfTitle = ColumnText(query.get(), 8);
    job.hrtfPath = ColumnText(query.get(), 9);
    job.outputRoot = ColumnText(query.get(), 10);
    job.queueAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 11));
    job.historyJobId = std::max<int64_t>(0, sqlite3_column_int64(query.get(), 12));
    job.status = ColumnText(query.get(), 13);
    job.statusDetail = ColumnText(query.get(), 14);
    job.errorText = ColumnText(query.get(), 15);
    job.cancelRequested = sqlite3_column_int(query.get(), 16) != 0;
    job.spatialArtifactPath = ColumnText(query.get(), 17);
    job.binauralArtifactPath = ColumnText(query.get(), 18);
    return job;
}

std::vector<LibraryGenerationJobSnapshot> LoadRunningLibraryGenerationJobs(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT q.id, q.track_id, t.title, t.source_path, q.model_title, q.model_path, q.model_provenance_kind, q.model_provenance_value, q.hrtf_title, q.hrtf_path, q.output_root, "
        "q.attempt_number, q.history_job_id, q.status, q.status_detail, q.error_text, q.cancel_requested, "
        "t.spatial_path, t.binaural_path "
        "FROM library_generation_queue q "
        "JOIN library_tracks t ON t.id = q.track_id "
        "WHERE q.status = 'running' "
        "ORDER BY q.started_at_ms ASC, q.id ASC;");

    std::vector<LibraryGenerationJobSnapshot> jobs;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        LibraryGenerationJobSnapshot job;
        job.queueJobId = sqlite3_column_int64(query.get(), 0);
        job.trackId = sqlite3_column_int64(query.get(), 1);
        job.title = ColumnText(query.get(), 2);
        job.sourcePath = ColumnText(query.get(), 3);
        job.modelTitle = ColumnText(query.get(), 4);
        job.modelPath = ColumnText(query.get(), 5);
        job.modelProvenanceKind = ColumnText(query.get(), 6);
        job.modelProvenanceValue = ColumnText(query.get(), 7);
        job.hrtfTitle = ColumnText(query.get(), 8);
        job.hrtfPath = ColumnText(query.get(), 9);
        job.outputRoot = ColumnText(query.get(), 10);
        job.queueAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 11));
        job.historyJobId = std::max<int64_t>(0, sqlite3_column_int64(query.get(), 12));
        job.status = ColumnText(query.get(), 13);
        job.statusDetail = ColumnText(query.get(), 14);
        job.errorText = ColumnText(query.get(), 15);
        job.cancelRequested = sqlite3_column_int(query.get(), 16) != 0;
        job.spatialArtifactPath = ColumnText(query.get(), 17);
        job.binauralArtifactPath = ColumnText(query.get(), 18);
        jobs.push_back(std::move(job));
    }

    return jobs;
}

void BindLibraryGenerationJobHistory(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t queueAttempt,
    int64_t historyJobId)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }
    if (queueAttempt <= 0)
    {
        throw std::runtime_error("The selected queue attempt is invalid.");
    }
    if (historyJobId == 0)
    {
        throw std::runtime_error("The selected shell history item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT status, attempt_number, history_job_id "
        "FROM library_generation_queue "
        "WHERE id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("The selected queue item could not be found.");
    }

    auto const status = ColumnText(query.get(), 0);
    auto const storedAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 1));
    auto const storedHistoryJobId = std::max<int64_t>(0, sqlite3_column_int64(query.get(), 2));
    if (storedAttempt != queueAttempt)
    {
        throw std::runtime_error("The selected queue item no longer matches the expected attempt.");
    }
    if (status != L"running")
    {
        throw std::runtime_error("Only running queue items can be bound to shell history.");
    }
    if (storedHistoryJobId == historyJobId)
    {
        return;
    }
    if (storedHistoryJobId != 0)
    {
        throw std::runtime_error("The selected queue item is already bound to a different shell history entry.");
    }

    auto update = Prepare(
        db.get(),
        "UPDATE library_generation_queue "
        "SET history_job_id = ? "
        "WHERE id = ? AND attempt_number = ? AND status = 'running' AND history_job_id = 0;");
    if (sqlite3_bind_int64(update.get(), 1, historyJobId) != SQLITE_OK ||
        sqlite3_bind_int64(update.get(), 2, queueJobId) != SQLITE_OK ||
        sqlite3_bind_int64(update.get(), 3, queueAttempt) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    StepDone(update, db.get());
    if (sqlite3_changes(db.get()) == 0)
    {
        throw std::runtime_error("The selected queue item changed before shell history could be bound.");
    }
}

std::optional<QueuedLibraryGenerationJob> TakeNextQueuedLibraryGenerationJob(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    return ExecuteImmediateTransaction(
        db.get(),
        [&]() -> std::optional<QueuedLibraryGenerationJob>
        {
            auto query = Prepare(
                db.get(),
                "SELECT q.id, t.id, t.title, t.source_path, q.model_title, q.model_path, q.model_provenance_kind, q.model_provenance_value, q.hrtf_title, q.hrtf_path, q.output_root, "
                "q.attempt_number, q.history_job_id, q.inference_solver, q.inference_solver_steps, q.sampling_order, q.mix_style_values, q.mix_style_label, q.generation_seed, q.regenerate_spatial_artifact, q.write_binaural_artifact, "
                "q.delete_spatial_artifact_after_binaural "
                "FROM library_generation_queue q "
                "JOIN library_tracks t ON t.id = q.track_id "
                "WHERE q.status = 'queued' "
                "ORDER BY q.sort_order ASC, q.id ASC "
                "LIMIT 1;");

            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                return std::nullopt;
            }

            QueuedLibraryGenerationJob job;
            job.queueJobId = sqlite3_column_int64(query.get(), 0);
            job.trackId = sqlite3_column_int64(query.get(), 1);
            job.title = ColumnText(query.get(), 2);
            job.sourcePath = ColumnText(query.get(), 3);
            job.modelTitle = ColumnText(query.get(), 4);
            job.modelPath = ColumnText(query.get(), 5);
            job.modelProvenanceKind = ColumnText(query.get(), 6);
            job.modelProvenanceValue = ColumnText(query.get(), 7);
            job.hrtfTitle = ColumnText(query.get(), 8);
            job.hrtfPath = ColumnText(query.get(), 9);
            job.outputRoot = ColumnText(query.get(), 10);
            job.queueAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 11));
            job.historyJobId = std::max<int64_t>(0, sqlite3_column_int64(query.get(), 12));
            job.inferenceSolver = ColumnText(query.get(), 13);
            job.inferenceSolverSteps = sqlite3_column_int64(query.get(), 14);
            job.samplingOrder = ColumnText(query.get(), 15);
            job.mixStyle = MixStyleValueSerialization::Deserialize(ColumnText(query.get(), 16));
            job.mixStyleLabel = ColumnText(query.get(), 17);
            job.generationSeed = sqlite3_column_int64(query.get(), 18);
            job.regenerateSpatialArtifact = sqlite3_column_int(query.get(), 19) != 0;
            job.writeBinauralArtifact = sqlite3_column_int(query.get(), 20) != 0;
            job.deleteSpatialArtifactAfterBinaural = sqlite3_column_int(query.get(), 21) != 0;

            auto const nowMs = CurrentTimeMs();
            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = ?, error_text = '', cancel_requested = 0, started_at_ms = ? "
                "WHERE id = ?;");
            BindText(updateQueue.get(), 1, L"running");
            BindText(updateQueue.get(), 2, L"Starting generation.");
            if (sqlite3_bind_int64(updateQueue.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, job.queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks SET generation_state = ?, last_error = '', updated_at_ms = ? WHERE id = ?;");
            BindText(updateTrack.get(), 1, L"running");
            if (sqlite3_bind_int64(updateTrack.get(), 2, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 3, job.trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());
            RebuildLibraryTrackSearchEntry(db.get(), job.trackId);

            return std::optional<QueuedLibraryGenerationJob>{std::move(job)};
        });
}

bool IsLibraryGenerationJobCancellationRequested(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t queueAttempt)
{
    if (queueJobId == 0 || queueAttempt <= 0)
    {
        return true;
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT status, attempt_number, cancel_requested "
        "FROM library_generation_queue "
        "WHERE id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return true;
    }

    auto const status = ColumnText(query.get(), 0);
    auto const storedAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 1));
    auto const cancelRequested = sqlite3_column_int(query.get(), 2) != 0;
    return status != L"running" || storedAttempt != queueAttempt || cancelRequested;
}

void UpdateLibraryGenerationJobProgress(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    std::wstring_view statusDetail)
{
    auto db = OpenDatabase(stateRootPath);
    auto statement = Prepare(
        db.get(),
        "UPDATE library_generation_queue SET status_detail = ? WHERE id = ? AND status = ?;");
    BindText(statement.get(), 1, statusDetail);
    if (sqlite3_bind_int64(statement.get(), 2, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    BindText(statement.get(), 3, L"running");
    StepDone(statement, db.get());
}

void CompleteLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    GenerationJobExecutionUpdate const& update)
{
    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto const nowMs = CurrentTimeMs();
            auto const hasSpatial = !update.spatialArtifactPath.empty() && fs::exists(update.spatialArtifactPath);
            auto const hasBinaural = !update.binauralArtifactPath.empty() && fs::exists(update.binauralArtifactPath);

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks SET "
                "spatial_path = ?, binaural_path = ?, has_spatial = ?, has_binaural = ?, "
                "generation_state = ?, last_error = '', updated_at_ms = ? "
                "WHERE id = ? AND generation_state IN ('queued', 'running');");
            BindText(updateTrack.get(), 1, update.spatialArtifactPath);
            BindText(updateTrack.get(), 2, update.binauralArtifactPath);
            if (sqlite3_bind_int(updateTrack.get(), 3, hasSpatial ? 1 : 0) != SQLITE_OK ||
                sqlite3_bind_int(updateTrack.get(), 4, hasBinaural ? 1 : 0) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(updateTrack.get(), 5, hasSpatial || hasBinaural ? L"generated" : L"idle");
            if (sqlite3_bind_int64(updateTrack.get(), 6, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 7, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());
            RebuildLibraryTrackSearchEntry(db.get(), trackId);

            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = ?, error_text = '', cancel_requested = 0, finished_at_ms = ? "
                "WHERE id = ? AND status = 'running';");
            BindText(updateQueue.get(), 1, L"completed");
            BindText(updateQueue.get(), 2, update.statusDetail);
            if (sqlite3_bind_int64(updateQueue.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());
        });
}

void FailLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    std::wstring_view errorText)
{
    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto const nowMs = CurrentTimeMs();

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks "
                "SET generation_state = ?, last_error = ?, updated_at_ms = ? "
                "WHERE id = ? AND generation_state IN ('queued', 'running');");
            BindText(updateTrack.get(), 1, L"failed");
            BindText(updateTrack.get(), 2, errorText);
            if (sqlite3_bind_int64(updateTrack.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 4, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());
            RebuildLibraryTrackSearchEntry(db.get(), trackId);

            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = '', error_text = ?, cancel_requested = 0, finished_at_ms = ? "
                "WHERE id = ? AND status IN ('queued', 'running');");
            BindText(updateQueue.get(), 1, L"failed");
            BindText(updateQueue.get(), 2, errorText);
            if (sqlite3_bind_int64(updateQueue.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());
        });
}
} // namespace Stereo2Spatial
