#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "LibraryStateDatabase.Roots.Internal.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
namespace LibraryDb = Stereo2Spatial::Detail::LibraryStateDatabase;
namespace LibraryRoots = Stereo2Spatial::Detail::LibraryStateDatabase::Roots;

using LibraryDb::BindText;
using LibraryDb::ColumnText;
using LibraryDb::CurrentTimeMs;
using LibraryDb::ExecuteImmediateTransaction;
using LibraryDb::OpenDatabase;
using LibraryDb::Prepare;
using LibraryDb::StepDone;
} // namespace

namespace Stereo2Spatial
{
void EnsureLibraryStateDatabase(std::wstring_view stateRootPath)
{
    bool schemaChanged = false;
    auto db = OpenDatabase(stateRootPath, &schemaChanged);
    if (!schemaChanged)
    {
        return;
    }

    auto const trackedRoots = LibraryRoots::LoadTrackedLibraryRoots(db.get());
    for (auto const& trackedRoot : trackedRoots)
    {
        if (fs::is_directory(trackedRoot.rootPath))
        {
            auto const scanResult = LibraryRoots::CollectLibraryRootScan(trackedRoot.rootPath);
            LibraryRoots::ApplyLibraryRootScanInTransaction(
                db.get(),
                trackedRoot.rootId,
                scanResult);
        }
    }
}

void AddLibraryRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath,
    LibraryScanCancellationCallback const& cancellationCallback)
{
    LibraryRoots::ThrowIfLibraryScanCancelled(
        cancellationCallback,
        "Library import was cancelled before validation completed.");
    auto const normalizedRoot = LibraryRoots::NormalizePath(fs::path(rootPath));
    if (normalizedRoot.empty() || !fs::is_directory(fs::path(normalizedRoot)))
    {
        throw std::runtime_error("Choose a valid library folder.");
    }

    auto const scanResult = LibraryRoots::CollectLibraryRootScan(
        fs::path(normalizedRoot),
        cancellationCallback);
    LibraryRoots::ThrowIfLibraryScanCancelled(
        cancellationCallback,
        "Library import was cancelled before the indexed state was committed.");
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto insert = Prepare(
                db.get(),
                "INSERT OR IGNORE INTO library_roots(root_path, added_at_ms) VALUES(?, ?);");
            BindText(insert.get(), 1, normalizedRoot);
            if (sqlite3_bind_int64(insert.get(), 2, nowMs) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(insert, db.get());

            auto rootQuery = Prepare(
                db.get(),
                "SELECT id, root_path FROM library_roots WHERE root_path = ?;");
            BindText(rootQuery.get(), 1, normalizedRoot);
            if (sqlite3_step(rootQuery.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("Failed to load the added library root.");
            }

            auto const rootId = sqlite3_column_int64(rootQuery.get(), 0);
            LibraryRoots::ApplyLibraryRootScan(db.get(), rootId, scanResult);
        });
}

LibraryRootRemovalResult RemoveLibraryRoot(std::wstring_view stateRootPath, std::wstring_view rootPath)
{
    auto const normalizedRoot = LibraryRoots::NormalizePath(fs::path(rootPath));
    if (normalizedRoot.empty())
    {
        throw std::runtime_error("The selected library folder is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    return ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            auto query = Prepare(
                db.get(),
                "SELECT r.id, r.root_path, "
                "(SELECT COUNT(*) FROM library_tracks t WHERE t.root_id = r.id), "
                "(SELECT COUNT(*) "
                " FROM library_generation_queue q "
                " JOIN library_tracks t ON t.id = q.track_id "
                " WHERE t.root_id = r.id), "
                "(SELECT COUNT(*) "
                " FROM library_generation_queue q "
                " JOIN library_tracks t ON t.id = q.track_id "
                " WHERE t.root_id = r.id AND q.status = 'running') "
                "FROM library_roots r "
                "WHERE r.root_path = ?;");
            BindText(query.get(), 1, normalizedRoot);
            if (sqlite3_step(query.get()) != SQLITE_ROW)
            {
                throw std::runtime_error("The selected library folder is no longer tracked.");
            }

            auto const rootId = sqlite3_column_int64(query.get(), 0);
            auto const storedRootPath = fs::path(ColumnText(query.get(), 1));
            auto const removedTrackCount = static_cast<size_t>(sqlite3_column_int64(query.get(), 2));
            auto const removedQueueJobCount = static_cast<size_t>(sqlite3_column_int64(query.get(), 3));
            auto const runningQueueJobCount = sqlite3_column_int64(query.get(), 4);
            if (runningQueueJobCount > 0)
            {
                throw std::runtime_error("Stop running generation for this library folder before removing it.");
            }

            auto remove = Prepare(
                db.get(),
                "DELETE FROM library_roots WHERE id = ?;");
            if (sqlite3_bind_int64(remove.get(), 1, rootId) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db.get()));
            }
            StepDone(remove, db.get());

            LibraryRootRemovalResult result;
            result.removedRootPath = normalizedRoot;
            result.displayName = storedRootPath.filename().native();
            if (result.displayName.empty())
            {
                result.displayName = storedRootPath.native();
            }
            result.removedTrackCount = removedTrackCount;
            result.removedQueueJobCount = removedQueueJobCount;
            return result;
        });
}

void RescanLibraryRoots(
    std::wstring_view stateRootPath,
    LibraryScanCancellationCallback const& cancellationCallback)
{
    auto db = OpenDatabase(stateRootPath);
    auto const trackedRoots = LibraryRoots::LoadTrackedLibraryRoots(db.get());

    for (auto const& trackedRoot : trackedRoots)
    {
        LibraryRoots::ThrowIfLibraryScanCancelled(
            cancellationCallback,
            "Library refresh was cancelled before the next root started.");
        if (fs::is_directory(trackedRoot.rootPath))
        {
            auto const scanResult = LibraryRoots::CollectLibraryRootScan(
                trackedRoot.rootPath,
                cancellationCallback);
            LibraryRoots::ThrowIfLibraryScanCancelled(
                cancellationCallback,
                "Library refresh was cancelled before the scanned root was committed.");
            LibraryRoots::ApplyLibraryRootScanInTransaction(
                db.get(),
                trackedRoot.rootId,
                scanResult);
        }
    }
}

std::vector<LibraryRootSnapshot> LoadLibraryRoots(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT r.root_path, "
        "(SELECT COUNT(*) FROM library_tracks t WHERE t.root_id = r.id), "
        "(SELECT COUNT(*) FROM library_tracks t WHERE t.root_id = r.id AND t.has_spatial = 1), "
        "(SELECT COUNT(*) FROM library_tracks t WHERE t.root_id = r.id AND t.has_binaural = 1), "
        "(SELECT COUNT(*) FROM library_scan_failures f WHERE f.root_id = r.id) "
        "FROM library_roots r "
        "ORDER BY r.root_path ASC;");

    std::vector<LibraryRootSnapshot> roots;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        LibraryRootSnapshot root;
        root.pathText = ColumnText(query.get(), 0);
        root.title = fs::path(root.pathText).filename().native();
        if (root.title.empty())
        {
            root.title = root.pathText;
        }

        auto const trackCount = sqlite3_column_int(query.get(), 1);
        auto const spatialCount = sqlite3_column_int(query.get(), 2);
        auto const binauralCount = sqlite3_column_int(query.get(), 3);
        auto const scanFailureCount = sqlite3_column_int(query.get(), 4);
        root.summary =
            std::to_wstring(trackCount) + L" track(s) | " +
            std::to_wstring(spatialCount) + L" spatial | " +
            std::to_wstring(binauralCount) + L" binaural";
        if (scanFailureCount > 0)
        {
            root.summary += L" | " + std::to_wstring(scanFailureCount) + L" source issue(s)";
        }
        roots.push_back(std::move(root));
    }

    return roots;
}

size_t CountLibraryScanFailures(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(db.get(), "SELECT COUNT(*) FROM library_scan_failures;");
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return 0;
    }

    return static_cast<size_t>(sqlite3_column_int64(query.get(), 0));
}

size_t CountLibraryScanFailuresForRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath)
{
    auto const normalizedRoot = LibraryRoots::NormalizePath(fs::path(rootPath));
    if (normalizedRoot.empty())
    {
        return 0;
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT COUNT(*) "
        "FROM library_scan_failures f "
        "JOIN library_roots r ON r.id = f.root_id "
        "WHERE r.root_path = ?;");
    BindText(query.get(), 1, normalizedRoot);
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return 0;
    }

    return static_cast<size_t>(sqlite3_column_int64(query.get(), 0));
}

std::vector<LibraryScanFailureSnapshot> LoadLibraryScanFailures(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT r.root_path, f.source_path, f.error_text, f.updated_at_ms "
        "FROM library_scan_failures f "
        "JOIN library_roots r ON r.id = f.root_id "
        "ORDER BY f.updated_at_ms DESC, f.id DESC;");

    std::vector<LibraryScanFailureSnapshot> failures;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        LibraryScanFailureSnapshot failure;
        failure.rootPath = ColumnText(query.get(), 0);
        failure.sourcePath = ColumnText(query.get(), 1);
        failure.errorText = ColumnText(query.get(), 2);
        failure.updatedAtMs = sqlite3_column_int64(query.get(), 3);
        failures.push_back(std::move(failure));
    }

    return failures;
}
} // namespace Stereo2Spatial
