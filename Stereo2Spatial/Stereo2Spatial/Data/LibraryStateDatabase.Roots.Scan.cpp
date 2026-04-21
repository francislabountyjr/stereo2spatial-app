#include "LibraryStateDatabase.Roots.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "LibraryStateDatabase.Internal.h"
#include "Shell/Library/LibraryMaintenance.h"
#include "Backend/Audio/AudioFile.h"

#include <winrt/base.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace
{
namespace fs = std::filesystem;
namespace LibraryDb = Stereo2Spatial::Detail::LibraryStateDatabase;
namespace LibraryRoots = Stereo2Spatial::Detail::LibraryStateDatabase::Roots;

using LibraryDb::BindText;
using LibraryDb::ColumnText;
using LibraryDb::CurrentTimeMs;
using LibraryDb::ExecuteImmediateTransaction;
using LibraryDb::Prepare;
using LibraryDb::RebuildLibraryTrackSearchEntriesForRoot;
using LibraryDb::StepDone;

std::wstring ToWideMessage(std::exception const& error)
{
    auto const message = winrt::to_hstring(error.what());
    return std::wstring(message.c_str(), message.size());
}

std::wstring ToWideMessage(std::error_code const& error)
{
    auto const message = winrt::to_hstring(error.message());
    return std::wstring(message.c_str(), message.size());
}

struct SourcePathMetadata
{
    int64_t modifiedTimeMs = 0;
    int64_t sizeBytes = 0;
};

bool IsSupportedLibraryAudioFile(fs::path const& path)
{
    static constexpr std::array<std::wstring_view, 9> kSupportedExtensions{
        L"wav",
        L"flac",
        L"mp3",
        L"ogg",
        L"m4a",
        L"aac",
        L"aif",
        L"aiff",
        L"wma",
    };

    auto extension = path.extension().native();
    if (!extension.empty() && extension.front() == L'.')
    {
        extension.erase(extension.begin());
    }

    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](wchar_t value)
        {
            return static_cast<wchar_t>(::towlower(value));
        });

    return std::find(kSupportedExtensions.begin(), kSupportedExtensions.end(), extension) != kSupportedExtensions.end();
}

std::wstring LowercaseExtension(fs::path const& path)
{
    auto extension = path.extension().native();
    if (!extension.empty() && extension.front() == L'.')
    {
        extension.erase(extension.begin());
    }

    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](wchar_t value)
        {
            return static_cast<wchar_t>(::towlower(value));
        });

    return extension;
}

std::wstring RelativeSidecarStem(fs::path const& rootPath, fs::path const& sourcePath)
{
    std::error_code error;
    auto const relativePath = fs::relative(sourcePath, rootPath, error);
    auto const safeRelativePath = error ? sourcePath.filename() : relativePath;

    auto relativeBase = safeRelativePath.parent_path();
    relativeBase /= safeRelativePath.stem();
    return LibraryRoots::NormalizePath(relativeBase);
}

bool HasSameStemCollision(fs::path const& rootPath, fs::path const& sourcePath)
{
    std::error_code error;
    for (auto const& entry : fs::directory_iterator(sourcePath.parent_path(), fs::directory_options::skip_permission_denied, error))
    {
        if (!entry.is_regular_file() || !IsSupportedLibraryAudioFile(entry.path()))
        {
            continue;
        }

        auto const candidatePath = entry.path().lexically_normal();
        if (candidatePath == sourcePath.lexically_normal())
        {
            continue;
        }

        if (candidatePath.stem().native() != sourcePath.stem().native())
        {
            continue;
        }

        if (LowercaseExtension(candidatePath) == LowercaseExtension(sourcePath))
        {
            continue;
        }

        auto const relativePath = fs::relative(candidatePath, rootPath, error);
        if (!error && !relativePath.empty() && relativePath.native().rfind(L"..", 0) != 0)
        {
            return true;
        }
    }

    return false;
}

std::wstring CollisionSafeSidecarFolderKey(fs::path const& rootPath, fs::path const& sourcePath)
{
    auto const relativeStem = RelativeSidecarStem(rootPath, sourcePath);
    if (!HasSameStemCollision(rootPath, sourcePath))
    {
        return relativeStem;
    }

    auto const extension = LowercaseExtension(sourcePath);
    if (extension.empty())
    {
        return relativeStem;
    }

    return relativeStem + L"__" + extension;
}

struct SidecarLayout
{
    std::wstring relativePath;
    std::wstring outputRoot;
    std::wstring spatialPath;
    std::wstring binauralPath;
};

SidecarLayout BuildSidecarLayout(fs::path const& rootPath, fs::path const& sourcePath)
{
    std::error_code error;
    auto const relativePath = fs::relative(sourcePath, rootPath, error);
    auto const safeRelativePath = error ? sourcePath.filename() : relativePath;
    auto const folderKey = CollisionSafeSidecarFolderKey(rootPath, sourcePath);
    auto const outputRoot = rootPath / L".stereo2spatial" / folderKey;
    return SidecarLayout{
        LibraryRoots::NormalizePath(safeRelativePath),
        LibraryRoots::NormalizePath(outputRoot),
        LibraryRoots::NormalizePath(outputRoot / L"spatial_714.wav"),
        LibraryRoots::NormalizePath(outputRoot / L"binaural.wav"),
    };
}

void ClearLibraryScanFailure(sqlite3* db, fs::path const& sourcePath)
{
    auto remove = Prepare(
        db,
        "DELETE FROM library_scan_failures WHERE source_path = ?;");
    BindText(remove.get(), 1, LibraryRoots::NormalizePath(sourcePath));
    StepDone(remove, db);
}

SourcePathMetadata ReadSourcePathMetadata(fs::path const& sourcePath)
{
    std::error_code error;
    auto const modifiedTime = fs::last_write_time(sourcePath, error);
    auto const mtimeMs = error
                             ? 0
                             : std::chrono::duration_cast<std::chrono::milliseconds>(modifiedTime.time_since_epoch()).count();
    error.clear();
    auto const fileSize = fs::file_size(sourcePath, error);
    return SourcePathMetadata{
        mtimeMs,
        error ? 0 : static_cast<int64_t>(fileSize),
    };
}

LibraryRoots::LibraryScanFailureRecord BuildLibraryScanFailureRecord(
    fs::path const& sourcePath,
    std::wstring_view errorText)
{
    auto const normalizedSourcePath = LibraryRoots::NormalizePath(sourcePath);
    auto const metadata = ReadSourcePathMetadata(sourcePath);
    return LibraryRoots::LibraryScanFailureRecord{
        sourcePath,
        normalizedSourcePath,
        std::wstring(errorText),
        metadata.modifiedTimeMs,
        metadata.sizeBytes,
        CurrentTimeMs(),
    };
}

void UpsertLibraryScanFailure(
    sqlite3* db,
    int64_t rootId,
    LibraryRoots::LibraryScanFailureRecord const& failure)
{
    auto upsert = Prepare(
        db,
        "INSERT INTO library_scan_failures ("
        "root_id, source_path, error_text, source_mtime_ms, source_size_bytes, updated_at_ms"
        ") VALUES (?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(source_path) DO UPDATE SET "
        "root_id = excluded.root_id, "
        "error_text = excluded.error_text, "
        "source_mtime_ms = excluded.source_mtime_ms, "
        "source_size_bytes = excluded.source_size_bytes, "
        "updated_at_ms = excluded.updated_at_ms;");
    if (sqlite3_bind_int64(upsert.get(), 1, rootId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(upsert.get(), 2, failure.normalizedSourcePath);
    BindText(upsert.get(), 3, failure.errorText);
    if (sqlite3_bind_int64(upsert.get(), 4, failure.sourceMtimeMs) != SQLITE_OK ||
        sqlite3_bind_int64(upsert.get(), 5, failure.sourceSizeBytes) != SQLITE_OK ||
        sqlite3_bind_int64(upsert.get(), 6, failure.updatedAtMs) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    StepDone(upsert, db);

    ::Stereo2Spatial::LogDiagnosticsWarning(
        L"library.scan_failed",
        L"Library scan recorded a source issue.",
        L"source=" + failure.normalizedSourcePath + L"; error=" + failure.errorText);
}

void RemoveStaleLibraryScanFailures(
    sqlite3* db,
    int64_t rootId,
    std::unordered_set<std::wstring> const& seenSources)
{
    auto existingFailures = Prepare(
        db,
        "SELECT source_path FROM library_scan_failures WHERE root_id = ?;");
    if (sqlite3_bind_int64(existingFailures.get(), 1, rootId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    std::vector<std::wstring> staleSources;
    while (sqlite3_step(existingFailures.get()) == SQLITE_ROW)
    {
        auto const sourcePath = ColumnText(existingFailures.get(), 0);
        if (!seenSources.contains(sourcePath))
        {
            staleSources.push_back(sourcePath);
        }
    }

    auto remove = Prepare(
        db,
        "DELETE FROM library_scan_failures WHERE root_id = ? AND source_path = ?;");
    for (auto const& staleSource : staleSources)
    {
        sqlite3_reset(remove.get());
        sqlite3_clear_bindings(remove.get());
        if (sqlite3_bind_int64(remove.get(), 1, rootId) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        BindText(remove.get(), 2, staleSource);
        StepDone(remove, db);
    }
}

std::optional<LibraryRoots::ScannedLibraryTrackRecord> ScanLibraryTrackSource(
    fs::path const& rootPath,
    fs::path const& sourcePath,
    LibraryRoots::LibraryScanFailureRecord* failure)
{
    s2s::audio::AudioFileProbe probe;
    try
    {
        probe = s2s::audio::ProbeAudioFile(
            sourcePath,
            {
                .allowFrameCountingDecodeFallback = false,
            });
    }
    catch (std::exception const& error)
    {
        if (failure != nullptr)
        {
            *failure = BuildLibraryScanFailureRecord(sourcePath, ToWideMessage(error));
        }
        return std::nullopt;
    }
    catch (...)
    {
        if (failure != nullptr)
        {
            *failure = BuildLibraryScanFailureRecord(sourcePath, L"Audio probe failed.");
        }
        return std::nullopt;
    }

    auto const metadata = ReadSourcePathMetadata(sourcePath);
    auto const sidecars = BuildSidecarLayout(rootPath, sourcePath);
    auto const hasSpatial = fs::exists(sidecars.spatialPath);
    auto const hasBinaural = fs::exists(sidecars.binauralPath);

    LibraryRoots::ScannedLibraryTrackRecord record;
    record.sourcePath = sourcePath;
    record.normalizedSourcePath = LibraryRoots::NormalizePath(sourcePath);
    record.relativePath = sidecars.relativePath;
    record.outputRoot = sidecars.outputRoot;
    record.title = probe.title.empty() ? sourcePath.stem().native() : probe.title;
    record.artist = probe.artist;
    record.albumTitle = probe.albumTitle;
    record.albumArtist = probe.albumArtist;
    record.trackNumber = probe.trackNumber;
    record.extension = LowercaseExtension(sourcePath);
    record.durationMs = static_cast<int64_t>(std::llround(probe.durationSeconds * 1000.0));
    record.channelCount = static_cast<int>(probe.channelCount);
    record.sampleRate = static_cast<int>(probe.sampleRate);
    record.generationEligible = probe.channelCount == 1 || probe.channelCount == 2;
    record.spatialPath = sidecars.spatialPath;
    record.binauralPath = sidecars.binauralPath;
    record.hasSpatial = hasSpatial;
    record.hasBinaural = hasBinaural;
    record.generationState = hasSpatial || hasBinaural ? L"generated" : L"idle";
    record.sourceMtimeMs = metadata.modifiedTimeMs;
    record.sourceSizeBytes = metadata.sizeBytes;
    record.updatedAtMs = CurrentTimeMs();
    return record;
}

std::wstring DirectoryEnumerationFailureText(std::error_code const& error)
{
    auto const detail = ToWideMessage(error);
    if (detail.empty())
    {
        return L"Directory enumeration failed.";
    }

    return L"Directory enumeration failed: " + detail;
}

void UpsertScannedTrack(sqlite3* db, int64_t rootId, LibraryRoots::ScannedLibraryTrackRecord const& track)
{
    auto statement = Prepare(
        db,
        "INSERT INTO library_tracks ("
        "root_id, source_path, relative_path, output_root, title, artist, album_title, album_artist, track_number, extension, duration_ms, channel_count, sample_rate, "
        "generation_eligible, spatial_path, binaural_path, has_spatial, has_binaural, generation_state, last_error, "
        "source_mtime_ms, source_size_bytes, updated_at_ms"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(source_path) DO UPDATE SET "
        "root_id = excluded.root_id, "
        "relative_path = excluded.relative_path, "
        "output_root = excluded.output_root, "
        "title = excluded.title, "
        "artist = excluded.artist, "
        "album_title = excluded.album_title, "
        "album_artist = excluded.album_artist, "
        "track_number = excluded.track_number, "
        "extension = excluded.extension, "
        "duration_ms = excluded.duration_ms, "
        "channel_count = excluded.channel_count, "
        "sample_rate = excluded.sample_rate, "
        "generation_eligible = excluded.generation_eligible, "
        "spatial_path = excluded.spatial_path, "
        "binaural_path = excluded.binaural_path, "
        "has_spatial = excluded.has_spatial, "
        "has_binaural = excluded.has_binaural, "
        "generation_state = CASE "
        "WHEN library_tracks.generation_state IN ('queued', 'running') THEN library_tracks.generation_state "
        "WHEN library_tracks.generation_state = 'failed' AND excluded.has_spatial = 0 AND excluded.has_binaural = 0 THEN library_tracks.generation_state "
        "ELSE excluded.generation_state END, "
        "last_error = CASE "
        "WHEN library_tracks.generation_state = 'failed' AND excluded.has_spatial = 0 AND excluded.has_binaural = 0 THEN library_tracks.last_error "
        "WHEN library_tracks.generation_state IN ('queued', 'running') THEN library_tracks.last_error "
        "ELSE '' END, "
        "source_mtime_ms = excluded.source_mtime_ms, "
        "source_size_bytes = excluded.source_size_bytes, "
        "updated_at_ms = excluded.updated_at_ms;");

    if (sqlite3_bind_int64(statement.get(), 1, rootId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(statement.get(), 2, track.normalizedSourcePath);
    BindText(statement.get(), 3, track.relativePath);
    BindText(statement.get(), 4, track.outputRoot);
    BindText(statement.get(), 5, track.title);
    BindText(statement.get(), 6, track.artist);
    BindText(statement.get(), 7, track.albumTitle);
    BindText(statement.get(), 8, track.albumArtist);
    if (sqlite3_bind_int(statement.get(), 9, static_cast<int>(track.trackNumber)) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(statement.get(), 10, track.extension);
    if (sqlite3_bind_int64(statement.get(), 11, track.durationMs) != SQLITE_OK ||
        sqlite3_bind_int(statement.get(), 12, track.channelCount) != SQLITE_OK ||
        sqlite3_bind_int(statement.get(), 13, track.sampleRate) != SQLITE_OK ||
        sqlite3_bind_int(statement.get(), 14, track.generationEligible ? 1 : 0) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(statement.get(), 15, track.spatialPath);
    BindText(statement.get(), 16, track.binauralPath);
    if (sqlite3_bind_int(statement.get(), 17, track.hasSpatial ? 1 : 0) != SQLITE_OK ||
        sqlite3_bind_int(statement.get(), 18, track.hasBinaural ? 1 : 0) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(statement.get(), 19, track.generationState);
    BindText(statement.get(), 20, L"");
    if (sqlite3_bind_int64(statement.get(), 21, track.sourceMtimeMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 22, track.sourceSizeBytes) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 23, track.updatedAtMs) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    StepDone(statement, db);
    ClearLibraryScanFailure(db, track.sourcePath);
}
} // namespace

namespace Stereo2Spatial::Detail::LibraryStateDatabase::Roots
{
std::wstring NormalizePath(fs::path const& value)
{
    return value.lexically_normal().native();
}

void ThrowIfLibraryScanCancelled(
    Stereo2Spatial::LibraryScanCancellationCallback const& cancellationCallback,
    char const* detail)
{
    if (cancellationCallback && cancellationCallback())
    {
        throw Stereo2Spatial::LibraryMaintenanceOperationCancelledException(detail);
    }
}

LibraryRootScanResult CollectLibraryRootScan(
    fs::path const& rootPath,
    Stereo2Spatial::LibraryScanCancellationCallback const& cancellationCallback)
{
    LibraryRootScanResult result;
    ThrowIfLibraryScanCancelled(
        cancellationCallback,
        "Library scan was cancelled before directory traversal started.");

    std::error_code error;
    auto iterator = fs::recursive_directory_iterator(
        rootPath,
        fs::directory_options::skip_permission_denied,
        error);
    if (error)
    {
        auto const normalizedRootPath = NormalizePath(rootPath);
        result.observedSources.insert(normalizedRootPath);
        result.traversalComplete = false;
        result.failures.push_back(BuildLibraryScanFailureRecord(
            rootPath,
            DirectoryEnumerationFailureText(error)));
        return result;
    }

    for (; iterator != fs::recursive_directory_iterator(); iterator.increment(error))
    {
        ThrowIfLibraryScanCancelled(
            cancellationCallback,
            "Library scan was cancelled while traversing the library root.");
        if (error)
        {
            auto const failurePath = iterator != fs::recursive_directory_iterator()
                                         ? iterator->path().lexically_normal()
                                         : rootPath.lexically_normal();
            auto const normalizedFailurePath = NormalizePath(failurePath);
            if (result.observedSources.insert(normalizedFailurePath).second)
            {
                result.traversalComplete = false;
                result.failures.push_back(BuildLibraryScanFailureRecord(
                    failurePath,
                    DirectoryEnumerationFailureText(error)));
            }
            error.clear();
            continue;
        }

        auto const& entry = *iterator;
        auto const path = entry.path().lexically_normal();

        if (entry.is_directory() && path.filename() == L".stereo2spatial")
        {
            iterator.disable_recursion_pending();
            continue;
        }

        if (!entry.is_regular_file() || !IsSupportedLibraryAudioFile(path))
        {
            continue;
        }

        auto const normalizedSourcePath = NormalizePath(path);
        result.observedSources.insert(normalizedSourcePath);

        LibraryScanFailureRecord failure;
        ThrowIfLibraryScanCancelled(
            cancellationCallback,
            "Library scan was cancelled while reading a track source.");
        auto scannedTrack = ScanLibraryTrackSource(rootPath, path, &failure);
        if (scannedTrack.has_value())
        {
            result.tracks.push_back(std::move(*scannedTrack));
        }
        else
        {
            result.failures.push_back(std::move(failure));
        }
    }

    return result;
}

void ApplyLibraryRootScan(
    sqlite3* db,
    int64_t rootId,
    LibraryRootScanResult const& scanResult)
{
    for (auto const& track : scanResult.tracks)
    {
        UpsertScannedTrack(db, rootId, track);
    }
    for (auto const& failure : scanResult.failures)
    {
        UpsertLibraryScanFailure(db, rootId, failure);
    }

    if (scanResult.traversalComplete)
    {
        auto existingTracks = Prepare(
            db,
            "SELECT source_path FROM library_tracks WHERE root_id = ?;");
        if (sqlite3_bind_int64(existingTracks.get(), 1, rootId) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        std::vector<std::wstring> staleSources;
        while (sqlite3_step(existingTracks.get()) == SQLITE_ROW)
        {
            auto const sourcePath = ColumnText(existingTracks.get(), 0);
            if (!scanResult.observedSources.contains(sourcePath))
            {
                staleSources.push_back(sourcePath);
            }
        }

        auto deleteTrack = Prepare(
            db,
            "DELETE FROM library_tracks WHERE source_path = ?;");
        for (auto const& staleSource : staleSources)
        {
            sqlite3_reset(deleteTrack.get());
            sqlite3_clear_bindings(deleteTrack.get());
            BindText(deleteTrack.get(), 1, staleSource);
            StepDone(deleteTrack, db);
        }

        RemoveStaleLibraryScanFailures(db, rootId, scanResult.observedSources);
    }

    RebuildLibraryTrackSearchEntriesForRoot(db, rootId);
}

void ApplyLibraryRootScanInTransaction(
    sqlite3* db,
    int64_t rootId,
    LibraryRootScanResult const& scanResult)
{
    ExecuteImmediateTransaction(
        db,
        [&]
        {
            ApplyLibraryRootScan(db, rootId, scanResult);
        });
}

std::vector<TrackedLibraryRootRow> LoadTrackedLibraryRoots(sqlite3* db)
{
    auto query = Prepare(
        db,
        "SELECT id, root_path FROM library_roots ORDER BY root_path ASC;");

    std::vector<TrackedLibraryRootRow> roots;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        TrackedLibraryRootRow row;
        row.rootId = sqlite3_column_int64(query.get(), 0);
        row.rootPath = fs::path(ColumnText(query.get(), 1));
        roots.push_back(std::move(row));
    }

    return roots;
}
} // namespace Stereo2Spatial::Detail::LibraryStateDatabase::Roots
