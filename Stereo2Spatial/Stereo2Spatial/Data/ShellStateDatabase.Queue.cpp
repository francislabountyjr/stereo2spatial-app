#include "ShellStateDatabase.h"

#include "LibraryStateDatabase.h"
#include "MixStyleValueSerialization.h"
#include "ShellStateDatabase.Internal.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
namespace ShellDb = Stereo2Spatial::Detail::ShellStateDatabase;

using ShellDb::BindText;
using ShellDb::CurrentTimeMs;
using ShellDb::ExecuteImmediateTransaction;
using ShellDb::GenerationJobStatus;
using ShellDb::GenerationJobStatusToken;
using ShellDb::OpenDatabase;
using ShellDb::Prepare;
using ShellDb::StepDone;
using ShellDb::Utf8ToWide;
} // namespace

namespace Stereo2Spatial
{
int64_t StartQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    PreparedGenerationJob const& job,
    std::wstring_view statusDetail)
{
    if (job.queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }
    if (job.queueAttempt <= 0)
    {
        throw std::runtime_error("The selected queue attempt is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();
    return ExecuteImmediateTransaction(
        db.get(),
        [&]() -> int64_t
        {
            auto query = Prepare(
                db.get(),
                "SELECT status, attempt_number, history_job_id, cancel_requested, status_detail "
                "FROM library_generation_queue "
                "WHERE id = ?;");
            if (sqlite3_bind_int64(query.get(), 1, job.queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected queue item could not be found.");
            }

            auto const queueStatus =
                Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(query.get(), 0)));
            auto const storedAttempt = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 1));
            auto const storedHistoryJobId = std::max<int64_t>(0, sqlite3_column_int64(query.get(), 2));
            auto const cancelRequested = sqlite3_column_int(query.get(), 3) != 0;
            auto const queueStatusDetail =
                Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(query.get(), 4)));
            auto const effectiveStatusDetail =
                cancelRequested && !queueStatusDetail.empty()
                    ? queueStatusDetail
                    : std::wstring(statusDetail);
            if (queueStatus != L"running")
            {
                throw std::runtime_error("Only running queue items can start a generation execution.");
            }
            if (storedAttempt != job.queueAttempt)
            {
                throw std::runtime_error("The selected queue item no longer matches the expected attempt.");
            }

            if (storedHistoryJobId != 0)
            {
                auto existing = Prepare(
                    db.get(),
                    "SELECT id "
                    "FROM generation_jobs "
                    "WHERE id = ? AND queue_job_id = ? AND queue_attempt = ?;");
                if (sqlite3_bind_int64(existing.get(), 1, storedHistoryJobId) != SQLITE_OK ||
                    sqlite3_bind_int64(existing.get(), 2, job.queueJobId) != SQLITE_OK ||
                    sqlite3_bind_int64(existing.get(), 3, job.queueAttempt) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                if (sqlite3_step(existing.get()) != SQLITE_ROW)
                {
                    throw std::runtime_error("The queued generation job is already bound to a different history entry.");
                }

                auto updateExisting = Prepare(
                    db.get(),
                    "UPDATE generation_jobs "
                    "SET status = ?, status_detail = ?, error_text = '', "
                    "inference_solver = ?, inference_solver_steps = ?, sampling_order = ?, mix_style_values = ?, mix_style_label = ?, generation_seed = ?, "
                    "started_at_ms = COALESCE(started_at_ms, ?), updated_at_ms = ? "
                    "WHERE id = ? AND status IN ('Prepared', 'Running');");
                BindText(updateExisting.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Running));
                BindText(updateExisting.get(), 2, effectiveStatusDetail);
                BindText(updateExisting.get(), 3, job.inferenceSolver);
                if (sqlite3_bind_int64(updateExisting.get(), 4, job.inferenceSolverSteps) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                BindText(updateExisting.get(), 5, job.samplingOrder);
                BindText(
                    updateExisting.get(),
                    6,
                    MixStyleValueSerialization::Serialize(job.mixStyle));
                BindText(updateExisting.get(), 7, job.mixStyleLabel);
                if (sqlite3_bind_int64(updateExisting.get(), 8, job.generationSeed) != SQLITE_OK ||
                    sqlite3_bind_int64(updateExisting.get(), 9, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateExisting.get(), 10, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateExisting.get(), 11, storedHistoryJobId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateExisting, db.get());

                auto updateQueue = Prepare(
                    db.get(),
                    "UPDATE library_generation_queue "
                    "SET status_detail = CASE WHEN cancel_requested = 1 THEN status_detail ELSE ? END "
                    "WHERE id = ? AND attempt_number = ? AND status = 'running';");
                BindText(updateQueue.get(), 1, effectiveStatusDetail);
                if (sqlite3_bind_int64(updateQueue.get(), 2, job.queueJobId) != SQLITE_OK ||
                    sqlite3_bind_int64(updateQueue.get(), 3, job.queueAttempt) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateQueue, db.get());

                return storedHistoryJobId;
            }

            auto insert = Prepare(
                db.get(),
                "INSERT INTO generation_jobs ("
                "created_at_ms, updated_at_ms, session_name, input_title, input_path, "
                "model_title, model_path, model_provenance_kind, model_provenance_value, hrtf_title, hrtf_path, output_root, "
                "queue_job_id, queue_attempt, status, started_at_ms, status_detail, error_text, "
                "inference_solver, inference_solver_steps, sampling_order, mix_style_values, mix_style_label, generation_seed"
                ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");
            if (sqlite3_bind_int64(insert.get(), 1, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(insert.get(), 2, nowMs) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(insert.get(), 3, job.sessionName);
            BindText(insert.get(), 4, job.inputTitle);
            BindText(insert.get(), 5, job.inputPath);
            BindText(insert.get(), 6, job.modelTitle);
            BindText(insert.get(), 7, job.modelPath);
            BindText(insert.get(), 8, job.modelProvenanceKind);
            BindText(insert.get(), 9, job.modelProvenanceValue);
            BindText(insert.get(), 10, job.hrtfTitle);
            BindText(insert.get(), 11, job.hrtfPath);
            BindText(insert.get(), 12, job.outputRoot);
            if (sqlite3_bind_int64(insert.get(), 13, job.queueJobId) != SQLITE_OK ||
                sqlite3_bind_int64(insert.get(), 14, job.queueAttempt) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(insert.get(), 15, GenerationJobStatusToken(GenerationJobStatus::Running));
            if (sqlite3_bind_int64(insert.get(), 16, nowMs) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(insert.get(), 17, effectiveStatusDetail);
            BindText(insert.get(), 18, L"");
            BindText(insert.get(), 19, job.inferenceSolver);
            if (sqlite3_bind_int64(insert.get(), 20, job.inferenceSolverSteps) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(insert.get(), 21, job.samplingOrder);
            BindText(
                insert.get(),
                22,
                MixStyleValueSerialization::Serialize(job.mixStyle));
            BindText(insert.get(), 23, job.mixStyleLabel);
            if (sqlite3_bind_int64(insert.get(), 24, job.generationSeed) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(insert, db.get());

            auto const historyJobId = sqlite3_last_insert_rowid(db.get());
            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET history_job_id = ?, status_detail = CASE WHEN cancel_requested = 1 THEN status_detail ELSE ? END "
                "WHERE id = ? AND attempt_number = ? AND status = 'running' AND history_job_id = 0;");
            if (sqlite3_bind_int64(updateQueue.get(), 1, historyJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            BindText(updateQueue.get(), 2, effectiveStatusDetail);
            if (sqlite3_bind_int64(updateQueue.get(), 3, job.queueJobId) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, job.queueAttempt) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());
            if (sqlite3_changes(db.get()) == 0)
            {
                throw std::runtime_error("The selected queue item changed before history could be started.");
            }

            return historyJobId;
        });
}

void UpdateQueuedGenerationJobExecutionProgress(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t historyJobId,
    std::wstring_view statusDetail)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status_detail = ? "
                "WHERE id = ? AND status = 'running' AND cancel_requested = 0;");
            BindText(updateQueue.get(), 1, statusDetail);
            if (sqlite3_bind_int64(updateQueue.get(), 2, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());

            if (historyJobId != 0)
            {
                auto updateHistory = Prepare(
                    db.get(),
                    "UPDATE generation_jobs "
                    "SET status_detail = ?, updated_at_ms = ? "
                    "WHERE id = ? AND status = 'Running';");
                BindText(updateHistory.get(), 1, statusDetail);
                if (sqlite3_bind_int64(updateHistory.get(), 2, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 3, historyJobId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateHistory, db.get());
            }
        });
}

void CompleteQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    GenerationJobExecutionUpdate const& update)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }
    if (trackId == 0)
    {
        throw std::runtime_error("The selected library track is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();
    auto const hasSpatial =
        !update.spatialArtifactPath.empty() && fs::exists(fs::path(update.spatialArtifactPath));
    auto const hasBinaural =
        !update.binauralArtifactPath.empty() && fs::exists(fs::path(update.binauralArtifactPath));
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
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

            if (historyJobId != 0)
            {
                auto updateHistory = Prepare(
                    db.get(),
                    "UPDATE generation_jobs "
                    "SET status = ?, status_detail = ?, error_text = '', spatial_artifact_path = ?, "
                    "binaural_artifact_path = ?, warning_summary = ?, "
                    "input_sample_rate = ?, input_channel_count = ?, input_frame_count = ?, input_duration_seconds = ?, "
                    "output_sample_rate = ?, output_channel_count = ?, output_frame_count = ?, output_duration_seconds = ?, "
                    "finished_at_ms = ?, updated_at_ms = ? "
                    "WHERE id = ? AND status IN ('Prepared', 'Running');");
                BindText(updateHistory.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Completed));
                BindText(updateHistory.get(), 2, update.statusDetail);
                BindText(updateHistory.get(), 3, update.spatialArtifactPath);
                BindText(updateHistory.get(), 4, update.binauralArtifactPath);
                BindText(updateHistory.get(), 5, update.warningSummary);
                if (sqlite3_bind_int64(updateHistory.get(), 6, update.inputSampleRate) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 7, update.inputChannelCount) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 8, update.inputFrameCount) != SQLITE_OK ||
                    sqlite3_bind_double(updateHistory.get(), 9, update.inputDurationSeconds) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 10, update.outputSampleRate) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 11, update.outputChannelCount) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 12, update.outputFrameCount) != SQLITE_OK ||
                    sqlite3_bind_double(updateHistory.get(), 13, update.outputDurationSeconds) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 14, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 15, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 16, historyJobId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateHistory, db.get());
            }
        });

    RefreshLibraryTrackSearchEntry(stateRootPath, trackId);
}

void FailQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view errorText)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }
    if (trackId == 0)
    {
        throw std::runtime_error("The selected library track is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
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

            if (historyJobId != 0)
            {
                auto updateHistory = Prepare(
                    db.get(),
                    "UPDATE generation_jobs "
                    "SET status = ?, status_detail = '', error_text = ?, "
                    "finished_at_ms = ?, updated_at_ms = ? "
                    "WHERE id = ? AND status IN ('Prepared', 'Running');");
                BindText(updateHistory.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Failed));
                BindText(updateHistory.get(), 2, errorText);
                if (sqlite3_bind_int64(updateHistory.get(), 3, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 4, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 5, historyJobId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateHistory, db.get());
            }
        });

    RefreshLibraryTrackSearchEntry(stateRootPath, trackId);
}

void CancelQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view statusDetail)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }
    if (trackId == 0)
    {
        throw std::runtime_error("The selected library track is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto query = Prepare(
                db.get(),
                "SELECT has_spatial, has_binaural "
                "FROM library_tracks "
                "WHERE id = ?;");
            if (sqlite3_bind_int64(query.get(), 1, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected library track could not be found.");
            }

            auto const hasSpatial = sqlite3_column_int(query.get(), 0) != 0;
            auto const hasBinaural = sqlite3_column_int(query.get(), 1) != 0;

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks "
                "SET generation_state = ?, last_error = '', updated_at_ms = ? "
                "WHERE id = ? AND generation_state IN ('queued', 'running');");
            BindText(updateTrack.get(), 1, hasSpatial || hasBinaural ? L"generated" : L"idle");
            if (sqlite3_bind_int64(updateTrack.get(), 2, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 3, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());

            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = ?, error_text = '', cancel_requested = 0, finished_at_ms = ? "
                "WHERE id = ? AND status IN ('queued', 'running');");
            BindText(updateQueue.get(), 1, L"cancelled");
            BindText(updateQueue.get(), 2, statusDetail);
            if (sqlite3_bind_int64(updateQueue.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());

            if (historyJobId != 0)
            {
                auto updateHistory = Prepare(
                    db.get(),
                    "UPDATE generation_jobs "
                    "SET status = ?, status_detail = ?, error_text = '', "
                    "finished_at_ms = ?, updated_at_ms = ? "
                    "WHERE id = ? AND status IN ('Prepared', 'Running');");
                BindText(updateHistory.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Cancelled));
                BindText(updateHistory.get(), 2, statusDetail);
                if (sqlite3_bind_int64(updateHistory.get(), 3, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 4, nowMs) != SQLITE_OK ||
                    sqlite3_bind_int64(updateHistory.get(), 5, historyJobId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(updateHistory, db.get());
            }
        });

    RefreshLibraryTrackSearchEntry(stateRootPath, trackId);
}
} // namespace Stereo2Spatial
