#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "SqliteUtils.h"

#include <winsqlite/winsqlite3.h>

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
using DbHandle = Stereo2Spatial::Sqlite::DbHandle;
using Stereo2Spatial::Sqlite::BindText;
using Stereo2Spatial::Sqlite::EnsureColumn;
using Stereo2Spatial::Sqlite::EnsureSchemaVersionsTable;
using Stereo2Spatial::Sqlite::Execute;
using Stereo2Spatial::Sqlite::ExecuteImmediateTransaction;
using Stereo2Spatial::Sqlite::LoadSchemaVersion;
using Stereo2Spatial::Sqlite::OpenDatabasePath;
using Stereo2Spatial::Sqlite::Prepare;
using Stereo2Spatial::Sqlite::SharedStateDatabasePath;
using Stereo2Spatial::Sqlite::StepDone;
using Stereo2Spatial::Sqlite::StoreSchemaVersion;
using Stereo2Spatial::Sqlite::TableExists;
using Stereo2Spatial::Sqlite::TableHasColumn;

int64_t CurrentTimeMs()
{
    auto const now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

constexpr std::string_view kLibrarySchemaComponentName = "library_state";
constexpr int kCurrentLibrarySchemaVersion = 8;
int DetectLegacyLibrarySchemaVersion(sqlite3* db)
{
    auto const hasRoots = TableExists(db, "library_roots");
    auto const hasTracks = TableExists(db, "library_tracks");
    auto const hasQueue = TableExists(db, "library_generation_queue");
    auto const hasFailures = TableExists(db, "library_scan_failures");
    if (!hasRoots && !hasTracks && !hasQueue && !hasFailures)
    {
        return 0;
    }

    auto version = 1;
    if (hasTracks &&
        TableHasColumn(db, "library_tracks", "artist") &&
        TableHasColumn(db, "library_tracks", "album_title") &&
        TableHasColumn(db, "library_tracks", "album_artist") &&
        TableHasColumn(db, "library_tracks", "track_number") &&
        hasQueue &&
        TableHasColumn(db, "library_generation_queue", "inference_solver") &&
        TableHasColumn(db, "library_generation_queue", "inference_solver_steps") &&
        TableHasColumn(db, "library_generation_queue", "sort_order") &&
        TableHasColumn(db, "library_generation_queue", "regenerate_spatial_artifact") &&
        TableHasColumn(db, "library_generation_queue", "write_binaural_artifact") &&
        TableHasColumn(db, "library_generation_queue", "delete_spatial_artifact_after_binaural"))
    {
        version = 2;
    }

    if (hasQueue &&
        TableHasColumn(db, "library_generation_queue", "attempt_number") &&
        TableHasColumn(db, "library_generation_queue", "history_job_id") &&
        TableHasColumn(db, "library_generation_queue", "cancel_requested") &&
        hasFailures &&
        TableHasColumn(db, "library_scan_failures", "source_mtime_ms") &&
        TableHasColumn(db, "library_scan_failures", "source_size_bytes"))
    {
        version = 3;
    }

    if (hasQueue &&
        TableHasColumn(db, "library_generation_queue", "model_provenance_kind") &&
        TableHasColumn(db, "library_generation_queue", "model_provenance_value"))
    {
        version = 4;
    }

    if (TableExists(db, "library_track_search_cache") &&
        TableHasColumn(db, "library_track_search_cache", "updated_at_ms") &&
        TableExists(db, "library_track_search_grams"))
    {
        version = 5;
    }

    if (hasQueue &&
        TableHasColumn(db, "library_generation_queue", "generation_seed"))
    {
        version = 6;
    }

    if (hasQueue &&
        TableHasColumn(db, "library_generation_queue", "generation_seed") &&
        TableHasColumn(db, "library_generation_queue", "sampling_order"))
    {
        version = 7;
    }

    if (version == 7 && hasQueue &&
        TableHasColumn(db, "library_generation_queue", "mix_style_values") &&
        TableHasColumn(db, "library_generation_queue", "mix_style_label"))
    {
        version = 8;
    }

    return version;
}

void ApplyLibrarySchemaVersion1(sqlite3* db)
{
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_roots ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "root_path TEXT NOT NULL UNIQUE,"
        "added_at_ms INTEGER NOT NULL"
        ");");
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_tracks ("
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
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_generation_queue ("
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
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_scan_failures ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "root_id INTEGER NOT NULL REFERENCES library_roots(id) ON DELETE CASCADE,"
        "source_path TEXT NOT NULL UNIQUE,"
        "error_text TEXT NOT NULL,"
        "updated_at_ms INTEGER NOT NULL"
        ");");
}

void ApplyLibrarySchemaVersion2(sqlite3* db)
{
    EnsureColumn(db, "library_tracks", "artist", "artist TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "library_tracks", "album_title", "album_title TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "library_tracks", "album_artist", "album_artist TEXT NOT NULL DEFAULT ''");
    EnsureColumn(db, "library_tracks", "track_number", "track_number INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_generation_queue",
        "inference_solver",
        "inference_solver TEXT NOT NULL DEFAULT 'heun'");
    EnsureColumn(
        db,
        "library_generation_queue",
        "inference_solver_steps",
        "inference_solver_steps INTEGER NOT NULL DEFAULT 64");
    EnsureColumn(
        db,
        "library_generation_queue",
        "sort_order",
        "sort_order INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_generation_queue",
        "regenerate_spatial_artifact",
        "regenerate_spatial_artifact INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_generation_queue",
        "write_binaural_artifact",
        "write_binaural_artifact INTEGER NOT NULL DEFAULT 1");
    EnsureColumn(
        db,
        "library_generation_queue",
        "delete_spatial_artifact_after_binaural",
        "delete_spatial_artifact_after_binaural INTEGER NOT NULL DEFAULT 0");
}

void ApplyLibrarySchemaVersion3(sqlite3* db)
{
    EnsureColumn(
        db,
        "library_generation_queue",
        "attempt_number",
        "attempt_number INTEGER NOT NULL DEFAULT 1");
    EnsureColumn(
        db,
        "library_generation_queue",
        "history_job_id",
        "history_job_id INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_generation_queue",
        "cancel_requested",
        "cancel_requested INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_scan_failures",
        "source_mtime_ms",
        "source_mtime_ms INTEGER NOT NULL DEFAULT 0");
    EnsureColumn(
        db,
        "library_scan_failures",
        "source_size_bytes",
        "source_size_bytes INTEGER NOT NULL DEFAULT 0");
}

void ApplyLibrarySchemaVersion4(sqlite3* db)
{
    EnsureColumn(
        db,
        "library_generation_queue",
        "model_provenance_kind",
        "model_provenance_kind TEXT NOT NULL DEFAULT ''");
    EnsureColumn(
        db,
        "library_generation_queue",
        "model_provenance_value",
        "model_provenance_value TEXT NOT NULL DEFAULT ''");
}

void ApplyLibrarySchemaVersion5(sqlite3* db)
{
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_track_search_cache ("
        "track_id INTEGER PRIMARY KEY REFERENCES library_tracks(id) ON DELETE CASCADE,"
        "normalized_text TEXT NOT NULL DEFAULT '',"
        "updated_at_ms INTEGER NOT NULL DEFAULT 0"
        ");");
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS library_track_search_grams ("
        "track_id INTEGER NOT NULL REFERENCES library_tracks(id) ON DELETE CASCADE,"
        "gram TEXT NOT NULL,"
        "PRIMARY KEY(track_id, gram)"
        ");");
}

void ApplyLibrarySchemaVersion6(sqlite3* db)
{
    EnsureColumn(
        db,
        "library_generation_queue",
        "generation_seed",
        "generation_seed INTEGER NOT NULL DEFAULT 1337");
}

void ApplyLibrarySchemaVersion7(sqlite3* db)
{
    EnsureColumn(
        db,
        "library_generation_queue",
        "sampling_order",
        "sampling_order TEXT NOT NULL DEFAULT 'timestep_major'");
}

void ApplyLibrarySchemaVersion8(sqlite3* db)
{
    EnsureColumn(
        db,
        "library_generation_queue",
        "mix_style_values",
        "mix_style_values TEXT NOT NULL DEFAULT ''");
    EnsureColumn(
        db,
        "library_generation_queue",
        "mix_style_label",
        "mix_style_label TEXT NOT NULL DEFAULT ''");
}

int64_t CountRows(sqlite3* db, char const* sql)
{
    auto statement = Prepare(db, sql);
    if (sqlite3_step(statement.get()) != SQLITE_ROW)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    return sqlite3_column_int64(statement.get(), 0);
}

void FinalizeLibrarySchema(sqlite3* db)
{
    Execute(
        db,
        "UPDATE library_generation_queue SET attempt_number = 1 WHERE attempt_number <= 0;");
    Execute(
        db,
        "UPDATE library_generation_queue SET history_job_id = 0 WHERE history_job_id < 0;");
    Execute(
        db,
        "UPDATE library_generation_queue SET cancel_requested = 0 WHERE status <> 'running';");
    Execute(
        db,
        "UPDATE library_generation_queue SET sort_order = id WHERE sort_order = 0;");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_tracks_root_title "
        "ON library_tracks(root_id, title COLLATE NOCASE, id);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_tracks_artist_album_track "
        "ON library_tracks(artist COLLATE NOCASE, album_title COLLATE NOCASE, track_number, title COLLATE NOCASE, id);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_queue_status_id "
        "ON library_generation_queue(status, id);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_queue_status_sort_order_id "
        "ON library_generation_queue(status, sort_order, id);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_scan_failures_root_updated_at "
        "ON library_scan_failures(root_id, updated_at_ms DESC, id DESC);");
    Execute(
        db,
        "CREATE INDEX IF NOT EXISTS idx_library_track_search_grams_gram_track_id "
        "ON library_track_search_grams(gram, track_id);");
    Execute(
        db,
        "CREATE TRIGGER IF NOT EXISTS trg_library_tracks_touch_updated_at_ms "
        "AFTER UPDATE ON library_tracks "
        "FOR EACH ROW "
        "WHEN NEW.updated_at_ms = OLD.updated_at_ms "
        "BEGIN "
        "UPDATE library_tracks "
        "SET updated_at_ms = CASE "
        "WHEN CAST((julianday('now') - 2440587.5) * 86400000.0 AS INTEGER) <= OLD.updated_at_ms "
        "THEN OLD.updated_at_ms + 1 "
        "ELSE CAST((julianday('now') - 2440587.5) * 86400000.0 AS INTEGER) "
        "END "
        "WHERE id = NEW.id; "
        "END;");

    auto const trackCount =
        CountRows(db, "SELECT COUNT(*) FROM library_tracks;");
    auto const searchCacheCount =
        CountRows(db, "SELECT COUNT(*) FROM library_track_search_cache;");
    if (trackCount != searchCacheCount)
    {
        Stereo2Spatial::Detail::LibraryStateDatabase::RebuildAllLibraryTrackSearchEntries(db);
    }
}

void MigrateLibrarySchema(sqlite3* db, bool* schemaChanged)
{
    EnsureSchemaVersionsTable(db);

    auto const storedVersion = LoadSchemaVersion(db, kLibrarySchemaComponentName);
    auto currentVersion = storedVersion.value_or(DetectLegacyLibrarySchemaVersion(db));
    bool didChangeSchema = false;

    ExecuteImmediateTransaction(
        db,
        [&]
        {
            for (auto nextVersion = currentVersion + 1;
                 nextVersion <= kCurrentLibrarySchemaVersion;
                 ++nextVersion)
            {
                switch (nextVersion)
                {
                case 1:
                    ApplyLibrarySchemaVersion1(db);
                    break;
                case 2:
                    ApplyLibrarySchemaVersion2(db);
                    break;
                case 3:
                    ApplyLibrarySchemaVersion3(db);
                    break;
                case 4:
                    ApplyLibrarySchemaVersion4(db);
                    break;
                case 5:
                    ApplyLibrarySchemaVersion5(db);
                    break;
                case 6:
                    ApplyLibrarySchemaVersion6(db);
                    break;
                case 7:
                    ApplyLibrarySchemaVersion7(db);
                    break;
                case 8:
                    ApplyLibrarySchemaVersion8(db);
                    break;
                default:
                    throw std::runtime_error("Unsupported library schema migration step.");
                }

                StoreSchemaVersion(db, kLibrarySchemaComponentName, nextVersion);
                didChangeSchema = true;
            }

            FinalizeLibrarySchema(db);
            if (!storedVersion.has_value() || *storedVersion < kCurrentLibrarySchemaVersion)
            {
                StoreSchemaVersion(db, kLibrarySchemaComponentName, kCurrentLibrarySchemaVersion);
            }
        });

    if (schemaChanged != nullptr)
    {
        *schemaChanged = didChangeSchema;
    }
}

DbHandle OpenDatabase(std::wstring_view stateRootPath, bool* schemaChanged);
DbHandle OpenDatabase(std::wstring_view stateRootPath, bool* schemaChanged = nullptr)
{
    auto db = OpenDatabasePath(
        SharedStateDatabasePath(stateRootPath),
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX);
    Execute(db.get(), "PRAGMA journal_mode=WAL;");
    Execute(db.get(), "PRAGMA synchronous=NORMAL;");
    Execute(db.get(), "PRAGMA foreign_keys=ON;");
    MigrateLibrarySchema(db.get(), schemaChanged);
    return db;
}

std::wstring TrackGenerationStateForOutputs(bool hasSpatial, bool hasBinaural)
{
    return hasSpatial || hasBinaural ? L"generated" : L"idle";
}

} // namespace

namespace Stereo2Spatial::Detail::LibraryStateDatabase
{
DbHandle OpenDatabase(std::wstring_view stateRootPath, bool* schemaChanged)
{
    return ::OpenDatabase(stateRootPath, schemaChanged);
}

int64_t CurrentTimeMs()
{
    return ::CurrentTimeMs();
}

std::wstring TrackGenerationStateForOutputs(bool hasSpatial, bool hasBinaural)
{
    return ::TrackGenerationStateForOutputs(hasSpatial, hasBinaural);
}
} // namespace Stereo2Spatial::Detail::LibraryStateDatabase

namespace Stereo2Spatial
{
}
