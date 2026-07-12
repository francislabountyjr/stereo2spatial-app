#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "MixStyleValueSerialization.h"
#include "Backend/Model/InferenceDefaults.h"

#include <winrt/base.h>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace LibraryDb = Stereo2Spatial::Detail::LibraryStateDatabase;

using LibraryDb::BindText;
using LibraryDb::ColumnText;
using LibraryDb::CurrentTimeMs;
using LibraryDb::ExecuteImmediateTransaction;
using LibraryDb::OpenDatabase;
using LibraryDb::Prepare;
using LibraryDb::RebuildLibraryTrackSearchEntry;
using LibraryDb::StepDone;
using LibraryDb::TrackGenerationStateForOutputs;

std::wstring QueueSummary(
    std::wstring_view status,
    std::wstring_view statusDetail,
    std::wstring_view errorText,
    std::wstring_view modelTitle,
    std::wstring_view hrtfTitle)
{
    if (!errorText.empty())
    {
        return std::wstring(errorText);
    }

    if (!statusDetail.empty())
    {
        return std::wstring(statusDetail);
    }

    std::wstring summary = L"Model: " + std::wstring(modelTitle);
    if (!hrtfTitle.empty())
    {
        summary += L" | HRTF: " + std::wstring(hrtfTitle);
    }
    else
    {
        summary += L" | No HRTF selected";
    }

    if (status == L"queued")
    {
        return L"Queued. " + summary;
    }
    if (status == L"running")
    {
        return L"Running. " + summary;
    }
    if (status == L"completed")
    {
        return L"Completed. " + summary;
    }

    return summary;
}

std::wstring QueueStatusDisplay(std::wstring_view status)
{
    if (status == L"queued")
    {
        return L"Queued";
    }
    if (status == L"running")
    {
        return L"Running";
    }
    if (status == L"failed")
    {
        return L"Failed";
    }
    if (status == L"completed")
    {
        return L"Completed";
    }
    if (status == L"cancelled")
    {
        return L"Cancelled";
    }

    return std::wstring(status);
}

bool QueueCanPrioritize(std::wstring_view status, int queuedPosition)
{
    return status == L"queued" && queuedPosition > 1;
}

bool QueueCanCancel(std::wstring_view status, bool cancelRequested)
{
    return status == L"queued" || (status == L"running" && !cancelRequested);
}

bool QueueCanRetry(std::wstring_view status)
{
    return status == L"failed" || status == L"cancelled";
}

bool QueueCanRemove(std::wstring_view status)
{
    return status == L"failed" || status == L"completed" || status == L"cancelled";
}

int64_t NextQueuedSortOrder(sqlite3* db)
{
    auto statement = Prepare(
        db,
        "SELECT COALESCE(MAX(sort_order), 0) + 1 FROM library_generation_queue WHERE status = 'queued';");
    if (sqlite3_step(statement.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("Failed to calculate the next queue position.");
    }

    return sqlite3_column_int64(statement.get(), 0);
}

std::wstring LoadQueueableTrackOutputRoot(
    sqlite3* db,
    int64_t trackId,
    bool allowAlreadyQueuedNoOp)
{
    auto trackQuery = Prepare(
        db,
        "SELECT generation_eligible, output_root FROM library_tracks WHERE id = ?;");
    if (sqlite3_bind_int64(trackQuery.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    if (sqlite3_step(trackQuery.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("The selected library track could not be found.");
    }
    if (sqlite3_column_int(trackQuery.get(), 0) == 0)
    {
        throw std::runtime_error("This track is not eligible for stereo-to-spatial generation.");
    }

    auto const outputRoot = ColumnText(trackQuery.get(), 1);
    auto existing = Prepare(
        db,
        "SELECT COUNT(*) FROM library_generation_queue WHERE track_id = ? AND status IN ('queued', 'running');");
    if (sqlite3_bind_int64(existing.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    if (sqlite3_step(existing.get()) == SQLITE_ROW && sqlite3_column_int(existing.get(), 0) > 0)
    {
        if (allowAlreadyQueuedNoOp)
        {
            return {};
        }

        throw std::runtime_error("One or more selected tracks are already queued or running.");
    }

    return outputRoot;
}

void InsertQueuedTrackGeneration(
    sqlite3* db,
    int64_t trackId,
    std::wstring_view outputRoot,
    Stereo2Spatial::LibraryGenerationQueueBatchRequest const& request,
    Stereo2Spatial::LibraryGenerationQueueItemRequest const& item,
    int64_t sortOrder,
    int64_t nowMs)
{
    auto insert = Prepare(
        db,
        "INSERT INTO library_generation_queue ("
        "track_id, model_title, model_path, model_provenance_kind, model_provenance_value, hrtf_title, hrtf_path, output_root, status, status_detail, error_text, "
        "inference_solver, inference_solver_steps, sampling_order, mix_style_values, mix_style_label, generation_seed, regenerate_spatial_artifact, write_binaural_artifact, "
        "delete_spatial_artifact_after_binaural, attempt_number, cancel_requested, sort_order, created_at_ms"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");
    if (sqlite3_bind_int64(insert.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(insert.get(), 2, request.modelTitle);
    BindText(insert.get(), 3, request.modelPath);
    BindText(insert.get(), 4, request.modelProvenanceKind);
    BindText(insert.get(), 5, request.modelProvenanceValue);
    BindText(insert.get(), 6, request.hrtfTitle);
    BindText(insert.get(), 7, request.hrtfPath);
    BindText(insert.get(), 8, outputRoot);
    BindText(insert.get(), 9, L"queued");
    BindText(insert.get(), 10, L"Queued for generation.");
    BindText(insert.get(), 11, L"");
    BindText(
        insert.get(),
        12,
        request.inferenceSolver.empty()
            ? std::wstring{winrt::to_hstring(s2s::model::kDefaultInferenceSolver).c_str()}
            : request.inferenceSolver);
    BindText(
        insert.get(),
        14,
        request.samplingOrder.empty()
            ? std::wstring{L"timestep_major"}
            : request.samplingOrder);
    BindText(
        insert.get(),
        15,
        Stereo2Spatial::MixStyleValueSerialization::Serialize(request.mixStyle));
    BindText(insert.get(), 16, request.mixStyleLabel);
    auto const normalizedSeed = std::clamp<int64_t>(
        request.generationSeed,
        s2s::model::kMinimumInferenceSeed,
        s2s::model::kMaximumInferenceSeed);
    if (sqlite3_bind_int64(insert.get(), 13, std::max<int64_t>(1, request.inferenceSolverSteps)) != SQLITE_OK ||
        sqlite3_bind_int64(insert.get(), 17, normalizedSeed) != SQLITE_OK ||
        sqlite3_bind_int(insert.get(), 18, item.regenerateSpatialArtifact ? 1 : 0) != SQLITE_OK ||
        sqlite3_bind_int(insert.get(), 19, item.writeBinauralArtifact ? 1 : 0) != SQLITE_OK ||
        sqlite3_bind_int(insert.get(), 20, item.deleteSpatialArtifactAfterBinaural ? 1 : 0) != SQLITE_OK ||
        sqlite3_bind_int64(insert.get(), 21, 1) != SQLITE_OK ||
        sqlite3_bind_int(insert.get(), 22, 0) != SQLITE_OK ||
        sqlite3_bind_int64(insert.get(), 23, sortOrder) != SQLITE_OK ||
        sqlite3_bind_int64(insert.get(), 24, nowMs) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    StepDone(insert, db);

    auto updateTrack = Prepare(
        db,
        "UPDATE library_tracks SET generation_state = ?, last_error = '', updated_at_ms = ? WHERE id = ?;");
    BindText(updateTrack.get(), 1, L"queued");
    if (sqlite3_bind_int64(updateTrack.get(), 2, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(updateTrack.get(), 3, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    StepDone(updateTrack, db);
    RebuildLibraryTrackSearchEntry(db, trackId);
}
} // namespace

namespace Stereo2Spatial
{
std::vector<LibraryQueueSnapshot> LoadLibraryGenerationQueue(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT q.id, t.title, q.status, q.status_detail, q.error_text, t.source_path, q.model_title, q.hrtf_title, q.sort_order, q.finished_at_ms, q.cancel_requested "
        "FROM library_generation_queue q "
        "JOIN library_tracks t ON t.id = q.track_id "
        "WHERE q.status IN ('queued', 'running', 'failed', 'cancelled') "
        "ORDER BY CASE q.status "
        "WHEN 'running' THEN 0 "
        "WHEN 'queued' THEN 1 "
        "WHEN 'failed' THEN 2 "
        "WHEN 'cancelled' THEN 3 "
        "ELSE 4 END, "
        "CASE WHEN q.status = 'queued' THEN q.sort_order ELSE 0 END ASC, "
        "CASE WHEN q.status IN ('failed', 'cancelled', 'completed') THEN COALESCE(q.finished_at_ms, q.created_at_ms) ELSE 0 END DESC, "
        "q.id DESC;");

    std::vector<LibraryQueueSnapshot> items;
    int queuedPosition = 0;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        auto const status = ColumnText(query.get(), 2);
        auto const cancelRequested = sqlite3_column_int(query.get(), 10) != 0;
        if (status == L"queued")
        {
            ++queuedPosition;
        }

        LibraryQueueSnapshot item;
        item.queueJobId = sqlite3_column_int64(query.get(), 0);
        item.title = ColumnText(query.get(), 1);
        item.status = QueueStatusDisplay(status);
        item.summary = QueueSummary(
            status,
            ColumnText(query.get(), 3),
            ColumnText(query.get(), 4),
            ColumnText(query.get(), 6),
            ColumnText(query.get(), 7));
        item.pathText = ColumnText(query.get(), 5);
        item.canPrioritize = QueueCanPrioritize(status, queuedPosition);
        item.canCancel = QueueCanCancel(status, cancelRequested);
        item.canRetry = QueueCanRetry(status);
        item.canRemove = QueueCanRemove(status);
        items.push_back(std::move(item));
    }

    return items;
}

std::optional<int64_t> LoadLibraryTrackIdForQueueJob(std::wstring_view stateRootPath, int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        return std::nullopt;
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT track_id FROM library_generation_queue WHERE id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    return sqlite3_column_int64(query.get(), 0);
}

void EnqueueLibraryTrackGeneration(
    std::wstring_view stateRootPath,
    int64_t trackId,
    std::wstring_view modelTitle,
    std::wstring_view modelPath,
    std::wstring_view hrtfTitle,
    std::wstring_view hrtfPath,
    std::wstring_view inferenceSolver,
    int64_t inferenceSolverSteps,
    int64_t generationSeed,
    bool regenerateSpatialArtifact,
    bool writeBinauralArtifact,
    bool deleteSpatialArtifactAfterBinaural,
    std::wstring_view modelProvenanceKind,
    std::wstring_view modelProvenanceValue,
    std::wstring_view samplingOrder,
    std::optional<std::vector<float>> mixStyle,
    std::wstring_view mixStyleLabel)
{
    if (trackId == 0)
    {
        throw std::runtime_error("The selected library track is invalid.");
    }

    if (modelPath.empty())
    {
        throw std::runtime_error("Select a validated model bundle before queueing library generation.");
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto const outputRoot = LoadQueueableTrackOutputRoot(
                db.get(),
                trackId,
                true);
            if (outputRoot.empty())
            {
                return;
            }

            auto const nowMs = CurrentTimeMs();
            auto const nextSortOrder = NextQueuedSortOrder(db.get());

            LibraryGenerationQueueBatchRequest request;
            request.modelTitle = std::wstring(modelTitle);
            request.modelPath = std::wstring(modelPath);
            request.modelProvenanceKind = std::wstring(modelProvenanceKind);
            request.modelProvenanceValue = std::wstring(modelProvenanceValue);
            request.hrtfTitle = std::wstring(hrtfTitle);
            request.hrtfPath = std::wstring(hrtfPath);
            request.inferenceSolver = std::wstring(inferenceSolver);
            request.inferenceSolverSteps = inferenceSolverSteps;
            request.samplingOrder = std::wstring(samplingOrder);
            request.mixStyle = std::move(mixStyle);
            request.mixStyleLabel = std::wstring(mixStyleLabel);
            request.generationSeed = generationSeed;
            request.items.push_back(LibraryGenerationQueueItemRequest{
                .trackId = trackId,
                .regenerateSpatialArtifact = regenerateSpatialArtifact,
                .writeBinauralArtifact = writeBinauralArtifact,
                .deleteSpatialArtifactAfterBinaural = deleteSpatialArtifactAfterBinaural,
            });

            InsertQueuedTrackGeneration(
                db.get(),
                trackId,
                outputRoot,
                request,
                request.items.front(),
                nextSortOrder,
                nowMs);
        });
}

void EnqueueLibraryTrackGenerationBatch(
    std::wstring_view stateRootPath,
    LibraryGenerationQueueBatchRequest const& request)
{
    if (request.modelPath.empty())
    {
        throw std::runtime_error("Select a validated model bundle before queueing library generation.");
    }
    if (request.items.empty())
    {
        return;
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            std::vector<std::pair<LibraryGenerationQueueItemRequest const*, std::wstring>> queueableItems;
            queueableItems.reserve(request.items.size());
            for (auto const& item : request.items)
            {
                if (item.trackId == 0)
                {
                    throw std::runtime_error("The selected library track is invalid.");
                }

                auto const outputRoot = LoadQueueableTrackOutputRoot(
                    db.get(),
                    item.trackId,
                    false);
                queueableItems.emplace_back(&item, outputRoot);
            }

            auto const nowMs = CurrentTimeMs();
            auto nextSortOrder = NextQueuedSortOrder(db.get());
            for (auto const& [item, outputRoot] : queueableItems)
            {
                InsertQueuedTrackGeneration(
                    db.get(),
                    item->trackId,
                    outputRoot,
                    request,
                    *item,
                    nextSortOrder++,
                    nowMs);
            }
        });
}

void PrioritizeLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto query = Prepare(
                db.get(),
                "SELECT status FROM library_generation_queue WHERE id = ?;");
            if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected queue item could not be found.");
            }

            auto const status = ColumnText(query.get(), 0);
            if (status != L"queued")
            {
                throw std::runtime_error("Only queued jobs can be prioritized.");
            }

            auto queuedQuery = Prepare(
                db.get(),
                "SELECT id FROM library_generation_queue "
                "WHERE status = 'queued' "
                "ORDER BY sort_order ASC, id ASC;");

            std::vector<int64_t> queuedJobIds;
            while (sqlite3_step(queuedQuery.get()) == SQLITE_ROW)
            {
                queuedJobIds.push_back(sqlite3_column_int64(queuedQuery.get(), 0));
            }

            auto const selectedIt = std::find(queuedJobIds.begin(), queuedJobIds.end(), queueJobId);
            if (selectedIt == queuedJobIds.end())
            {
                throw std::runtime_error("The selected queue item could not be prioritized.");
            }

            if (selectedIt == queuedJobIds.begin())
            {
                return;
            }

            queuedJobIds.erase(selectedIt);
            queuedJobIds.insert(queuedJobIds.begin(), queueJobId);

            auto update = Prepare(
                db.get(),
                "UPDATE library_generation_queue SET sort_order = ? WHERE id = ?;");
            int64_t sortOrder = 1;
            for (auto const queuedId : queuedJobIds)
            {
                sqlite3_reset(update.get());
                sqlite3_clear_bindings(update.get());
                if (sqlite3_bind_int64(update.get(), 1, sortOrder) != SQLITE_OK ||
                    sqlite3_bind_int64(update.get(), 2, queuedId) != SQLITE_OK)
                {
                    throw std::runtime_error(sqlite3_errmsg(db.get()));
                }
                StepDone(update, db.get());
                ++sortOrder;
            }
        });
}

void CancelLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto query = Prepare(
                db.get(),
                "SELECT q.track_id, q.status, q.cancel_requested, t.has_spatial, t.has_binaural "
                "FROM library_generation_queue q "
                "JOIN library_tracks t ON t.id = q.track_id "
                "WHERE q.id = ?;");
            if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected queue item could not be found.");
            }

            auto const trackId = sqlite3_column_int64(query.get(), 0);
            auto const status = ColumnText(query.get(), 1);
            auto const cancelRequested = sqlite3_column_int(query.get(), 2) != 0;
            auto const hasSpatial = sqlite3_column_int(query.get(), 3) != 0;
            auto const hasBinaural = sqlite3_column_int(query.get(), 4) != 0;
            if (status == L"running")
            {
                if (!cancelRequested)
                {
                    auto updateQueue = Prepare(
                        db.get(),
                        "UPDATE library_generation_queue "
                        "SET cancel_requested = 1, status_detail = ? "
                        "WHERE id = ? AND status = 'running';");
                    BindText(
                        updateQueue.get(),
                        1,
                        L"Cancellation requested. Generation will stop at the next safe checkpoint.");
                    if (sqlite3_bind_int64(updateQueue.get(), 2, queueJobId) != SQLITE_OK)
                    {
                        throw std::runtime_error(sqlite3_errmsg(db.get()));
                    }
                    StepDone(updateQueue, db.get());
                }

                return;
            }

            if (status != L"queued")
            {
                throw std::runtime_error("Only queued or running jobs can be cancelled.");
            }

            auto const nowMs = CurrentTimeMs();
            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = ?, error_text = '', cancel_requested = 0, finished_at_ms = ? "
                "WHERE id = ?;");
            BindText(updateQueue.get(), 1, L"cancelled");
            BindText(updateQueue.get(), 2, L"Cancelled before generation started.");
            if (sqlite3_bind_int64(updateQueue.get(), 3, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks SET generation_state = ?, last_error = '', updated_at_ms = ? WHERE id = ?;");
            BindText(updateTrack.get(), 1, TrackGenerationStateForOutputs(hasSpatial, hasBinaural));
            if (sqlite3_bind_int64(updateTrack.get(), 2, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 3, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());
            RebuildLibraryTrackSearchEntry(db.get(), trackId);
        });
}

void RetryLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto query = Prepare(
                db.get(),
                "SELECT track_id, status, attempt_number FROM library_generation_queue WHERE id = ?;");
            if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected queue item could not be found.");
            }

            auto const trackId = sqlite3_column_int64(query.get(), 0);
            auto const status = ColumnText(query.get(), 1);
            auto const attemptNumber = std::max<int64_t>(1, sqlite3_column_int64(query.get(), 2));
            if (!(status == L"failed" || status == L"cancelled"))
            {
                throw std::runtime_error("Only failed or cancelled jobs can be retried.");
            }

            auto duplicateQuery = Prepare(
                db.get(),
                "SELECT COUNT(*) FROM library_generation_queue "
                "WHERE track_id = ? AND id <> ? AND status IN ('queued', 'running');");
            if (sqlite3_bind_int64(duplicateQuery.get(), 1, trackId) != SQLITE_OK ||
                sqlite3_bind_int64(duplicateQuery.get(), 2, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            if (sqlite3_step(duplicateQuery.get()) == SQLITE_ROW && sqlite3_column_int(duplicateQuery.get(), 0) > 0)
            {
                throw std::runtime_error("This track is already queued or running.");
            }

            auto const nowMs = CurrentTimeMs();
            auto const nextSortOrder = NextQueuedSortOrder(db.get());

            auto updateQueue = Prepare(
                db.get(),
                "UPDATE library_generation_queue "
                "SET status = ?, status_detail = ?, error_text = '', attempt_number = ?, history_job_id = 0, cancel_requested = 0, sort_order = ?, created_at_ms = ?, started_at_ms = NULL, finished_at_ms = NULL "
                "WHERE id = ?;");
            BindText(updateQueue.get(), 1, L"queued");
            BindText(updateQueue.get(), 2, L"Queued for generation.");
            if (sqlite3_bind_int64(updateQueue.get(), 3, attemptNumber + 1) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 4, nextSortOrder) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 5, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateQueue.get(), 6, queueJobId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateQueue, db.get());

            auto updateTrack = Prepare(
                db.get(),
                "UPDATE library_tracks SET generation_state = ?, last_error = '', updated_at_ms = ? WHERE id = ?;");
            BindText(updateTrack.get(), 1, L"queued");
            if (sqlite3_bind_int64(updateTrack.get(), 2, nowMs) != SQLITE_OK ||
                sqlite3_bind_int64(updateTrack.get(), 3, trackId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(updateTrack, db.get());
            RebuildLibraryTrackSearchEntry(db.get(), trackId);
        });
}

void RemoveLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId)
{
    if (queueJobId == 0)
    {
        throw std::runtime_error("The selected queue item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT status FROM library_generation_queue WHERE id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("The selected queue item could not be found.");
    }

    auto const status = ColumnText(query.get(), 0);
    if (!QueueCanRemove(status))
    {
        throw std::runtime_error("Only finished queue items can be removed.");
    }

    auto remove = Prepare(
        db.get(),
        "DELETE FROM library_generation_queue WHERE id = ?;");
    if (sqlite3_bind_int64(remove.get(), 1, queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    StepDone(remove, db.get());
}
} // namespace Stereo2Spatial
