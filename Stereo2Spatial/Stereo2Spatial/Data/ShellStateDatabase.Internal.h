#pragma once

#include "SqliteUtils.h"

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string_view>

#include <winsqlite/winsqlite3.h>

namespace Stereo2Spatial::Detail::ShellStateDatabase
{
using DbHandle = Sqlite::DbHandle;
using StatementHandle = Sqlite::StatementHandle;
using Sqlite::BindText;
using Sqlite::EnsureColumn;
using Sqlite::EnsureSchemaVersionsTable;
using Sqlite::Execute;
using Sqlite::ExecuteImmediateTransaction;
using Sqlite::LoadSchemaVersion;
using Sqlite::OpenDatabasePath;
using Sqlite::Prepare;
using Sqlite::SharedStateDatabasePath;
using Sqlite::StepDone;
using Sqlite::StoreSchemaVersion;
using Sqlite::TableExists;
using Sqlite::TableHasColumn;
using Sqlite::Utf8ToWide;

inline bool HasColumn(sqlite3* db, char const* tableName, std::string_view columnName)
{
    return TableHasColumn(db, tableName, columnName);
}

constexpr std::string_view kShellSchemaComponentName = "shell_generation_jobs";
constexpr int kCurrentShellSchemaVersion = 8;

enum class GenerationJobStatus
{
    Prepared,
    Running,
    Completed,
    Failed,
    Cancelled,
};

inline std::optional<GenerationJobStatus> TryParseGenerationJobStatus(
    std::wstring_view const status)
{
    if (status == L"Prepared")
    {
        return GenerationJobStatus::Prepared;
    }

    if (status == L"Running")
    {
        return GenerationJobStatus::Running;
    }

    if (status == L"Completed" || status == L"Ready")
    {
        return GenerationJobStatus::Completed;
    }

    if (status == L"Failed")
    {
        return GenerationJobStatus::Failed;
    }

    if (status == L"Cancelled")
    {
        return GenerationJobStatus::Cancelled;
    }

    return std::nullopt;
}

inline std::wstring_view GenerationJobStatusToken(
    GenerationJobStatus const status)
{
    switch (status)
    {
    case GenerationJobStatus::Prepared:
        return L"Prepared";
    case GenerationJobStatus::Running:
        return L"Running";
    case GenerationJobStatus::Completed:
        return L"Completed";
    case GenerationJobStatus::Failed:
        return L"Failed";
    case GenerationJobStatus::Cancelled:
        return L"Cancelled";
    default:
        throw std::runtime_error("Unsupported generation job status.");
    }
}

inline std::wstring NormalizeGenerationJobStatus(std::wstring_view const status)
{
    auto const parsedStatus = TryParseGenerationJobStatus(status);
    if (!parsedStatus.has_value())
    {
        return std::wstring(status);
    }

    return std::wstring(GenerationJobStatusToken(*parsedStatus));
}

inline int DetectLegacyShellSchemaVersion(sqlite3* db)
{
    if (!TableExists(db, "generation_jobs"))
    {
        return 0;
    }

    auto version = 1;
    if (HasColumn(db, "generation_jobs", "hrtf_title") &&
        HasColumn(db, "generation_jobs", "hrtf_path") &&
        HasColumn(db, "generation_jobs", "queue_job_id") &&
        HasColumn(db, "generation_jobs", "queue_attempt"))
    {
        version = 2;
    }

    if (version == 2 &&
        HasColumn(db, "generation_jobs", "started_at_ms") &&
        HasColumn(db, "generation_jobs", "finished_at_ms") &&
        HasColumn(db, "generation_jobs", "status_detail") &&
        HasColumn(db, "generation_jobs", "error_text") &&
        HasColumn(db, "generation_jobs", "input_preview_path") &&
        HasColumn(db, "generation_jobs", "input_sample_rate") &&
        HasColumn(db, "generation_jobs", "input_channel_count") &&
        HasColumn(db, "generation_jobs", "input_frame_count") &&
        HasColumn(db, "generation_jobs", "input_duration_seconds") &&
        HasColumn(db, "generation_jobs", "spatial_artifact_path") &&
        HasColumn(db, "generation_jobs", "binaural_artifact_path") &&
        HasColumn(db, "generation_jobs", "warning_summary") &&
        HasColumn(db, "generation_jobs", "output_sample_rate") &&
        HasColumn(db, "generation_jobs", "output_channel_count") &&
        HasColumn(db, "generation_jobs", "output_frame_count") &&
        HasColumn(db, "generation_jobs", "output_duration_seconds"))
    {
        version = 3;
    }

    if (version == 3 &&
        HasColumn(db, "generation_jobs", "model_provenance_kind") &&
        HasColumn(db, "generation_jobs", "model_provenance_value"))
    {
        version = 4;
    }

    if (version == 4 &&
        HasColumn(db, "generation_jobs", "inference_solver") &&
        HasColumn(db, "generation_jobs", "inference_solver_steps") &&
        HasColumn(db, "generation_jobs", "generation_seed"))
    {
        version = 5;
    }

    if (version == 5 && HasColumn(db, "generation_jobs", "sampling_order"))
    {
        version = 7;
    }

    if (version == 7 &&
        HasColumn(db, "generation_jobs", "mix_style_values") &&
        HasColumn(db, "generation_jobs", "mix_style_label"))
    {
        version = 8;
    }

    return version;
}

inline void ApplyShellSchemaVersion1(sqlite3* db)
{
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS generation_jobs ("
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
}

inline void ApplyShellSchemaVersion2(sqlite3* db)
{
    EnsureColumn(db, "generation_jobs", "hrtf_title", "hrtf_title TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "hrtf_path", "hrtf_path TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "queue_job_id", "queue_job_id INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "queue_attempt", "queue_attempt INTEGER NOT NULL DEFAULT 0");
}

inline void ApplyShellSchemaVersion3(sqlite3* db)
{
    EnsureColumn(db, "generation_jobs", "started_at_ms", "started_at_ms INTEGER");
    EnsureColumn(db, "generation_jobs", "finished_at_ms", "finished_at_ms INTEGER");
    EnsureColumn(db, "generation_jobs", "status_detail", "status_detail TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "error_text", "error_text TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "input_preview_path", "input_preview_path TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "input_sample_rate", "input_sample_rate INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "input_channel_count", "input_channel_count INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "input_frame_count", "input_frame_count INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "input_duration_seconds", "input_duration_seconds REAL NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "spatial_artifact_path", "spatial_artifact_path TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "binaural_artifact_path", "binaural_artifact_path TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "warning_summary", "warning_summary TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "output_sample_rate", "output_sample_rate INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "output_channel_count", "output_channel_count INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "output_frame_count", "output_frame_count INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(db, "generation_jobs", "output_duration_seconds", "output_duration_seconds REAL NOT NULL DEFAULT 0");
}

inline void ApplyShellSchemaVersion4(sqlite3* db)
{
    EnsureColumn(db, "generation_jobs", "model_provenance_kind", "model_provenance_kind TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "generation_jobs", "model_provenance_value", "model_provenance_value TEXT NOT NULL DEFAULT ''");
}

inline void ApplyShellSchemaVersion5(sqlite3* db)
{
    EnsureColumn(db, "generation_jobs", "inference_solver", "inference_solver TEXT NOT NULL DEFAULT 'heun'");
    EnsureColumn(db, "generation_jobs", "inference_solver_steps", "inference_solver_steps INTEGER NOT NULL DEFAULT 64");
    EnsureColumn(db, "generation_jobs", "generation_seed", "generation_seed INTEGER NOT NULL DEFAULT 1337");
}

inline void ApplyShellSchemaVersion6(sqlite3* db)
{
    Execute(
        db,
        "UPDATE generation_jobs SET status = 'Completed' "
        "WHERE status = 'Ready';");
}

inline void ApplyShellSchemaVersion7(sqlite3* db)
{
    EnsureColumn(
        db,
        "generation_jobs",
        "sampling_order",
        "sampling_order TEXT NOT NULL DEFAULT 'timestep_major'");
}

inline void ApplyShellSchemaVersion8(sqlite3* db)
{
    EnsureColumn(
        db,
        "generation_jobs",
        "mix_style_values",
        "mix_style_values TEXT NOT NULL DEFAULT ''");
    EnsureColumn(
        db,
        "generation_jobs",
        "mix_style_label",
        "mix_style_label TEXT NOT NULL DEFAULT ''");
}

inline void FinalizeShellSchema(sqlite3* db)
{
    // Version 6 was a data-only migration and therefore cannot be inferred from an
    // unversioned legacy schema. Keep the normalization idempotent in finalization so
    // an otherwise-current unversioned database cannot strand the old status token.
    Execute(
        db,
        "UPDATE generation_jobs SET status = 'Completed' "
        "WHERE status = 'Ready';");
    Execute(
        db,
        "UPDATE generation_jobs SET queue_attempt = 1 "
        "WHERE queue_job_id <> 0 AND queue_attempt <= 0;");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_generation_jobs_created_at_ms "
        "ON generation_jobs(created_at_ms DESC, id DESC);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_generation_jobs_queue_job_id "
        "ON generation_jobs(queue_job_id, queue_attempt, id);");
}

inline void EnsureGenerationJobsSchema(sqlite3* db)
{
    Execute(db, "PRAGMA journal_mode=WAL;");
    Execute(db, "PRAGMA synchronous=NORMAL;");
    EnsureSchemaVersionsTable(db);

    auto const storedVersion = LoadSchemaVersion(db, kShellSchemaComponentName);
    auto const currentVersion = storedVersion.value_or(DetectLegacyShellSchemaVersion(db));

    ExecuteImmediateTransaction(
        db,
        [&]
        {
            for (auto nextVersion = currentVersion + 1;
                 nextVersion <= kCurrentShellSchemaVersion;
                 ++nextVersion)
            {
                switch (nextVersion)
                {
                case 1:
                    ApplyShellSchemaVersion1(db);
                    break;
                case 2:
                    ApplyShellSchemaVersion2(db);
                    break;
                case 3:
                    ApplyShellSchemaVersion3(db);
                    break;
                case 4:
                    ApplyShellSchemaVersion4(db);
                    break;
                case 5:
                    ApplyShellSchemaVersion5(db);
                    break;
                case 6:
                    ApplyShellSchemaVersion6(db);
                    break;
                case 7:
                    ApplyShellSchemaVersion7(db);
                    break;
                case 8:
                    ApplyShellSchemaVersion8(db);
                    break;
                default:
                    throw std::runtime_error("Unsupported shell schema migration step.");
                }

                StoreSchemaVersion(db, kShellSchemaComponentName, nextVersion);
            }

            FinalizeShellSchema(db);
            if (!storedVersion.has_value() || *storedVersion < kCurrentShellSchemaVersion)
            {
                StoreSchemaVersion(db, kShellSchemaComponentName, kCurrentShellSchemaVersion);
            }
        });
}

inline DbHandle OpenDatabase(std::wstring_view stateRootPath)
{
    auto db = OpenDatabasePath(
        SharedStateDatabasePath(stateRootPath),
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX);
    EnsureGenerationJobsSchema(db.get());
    return db;
}

inline int64_t CurrentTimeMs()
{
    auto const now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}
} // namespace Stereo2Spatial::Detail::ShellStateDatabase
