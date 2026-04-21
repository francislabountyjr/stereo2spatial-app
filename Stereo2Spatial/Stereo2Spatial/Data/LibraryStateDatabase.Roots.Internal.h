#pragma once

#include "LibraryStateDatabase.h"

#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

#include <winsqlite/winsqlite3.h>

namespace Stereo2Spatial::Detail::LibraryStateDatabase::Roots
{
struct TrackedLibraryRootRow
{
    int64_t rootId = 0;
    std::filesystem::path rootPath;
};

struct ScannedLibraryTrackRecord
{
    std::filesystem::path sourcePath;
    std::wstring normalizedSourcePath;
    std::wstring relativePath;
    std::wstring outputRoot;
    std::wstring title;
    std::wstring artist;
    std::wstring albumTitle;
    std::wstring albumArtist;
    uint32_t trackNumber = 0;
    std::wstring extension;
    int64_t durationMs = 0;
    int channelCount = 0;
    int sampleRate = 0;
    bool generationEligible = false;
    std::wstring spatialPath;
    std::wstring binauralPath;
    bool hasSpatial = false;
    bool hasBinaural = false;
    std::wstring generationState;
    int64_t sourceMtimeMs = 0;
    int64_t sourceSizeBytes = 0;
    int64_t updatedAtMs = 0;
};

struct LibraryScanFailureRecord
{
    std::filesystem::path sourcePath;
    std::wstring normalizedSourcePath;
    std::wstring errorText;
    int64_t sourceMtimeMs = 0;
    int64_t sourceSizeBytes = 0;
    int64_t updatedAtMs = 0;
};

struct LibraryRootScanResult
{
    std::vector<ScannedLibraryTrackRecord> tracks;
    std::vector<LibraryScanFailureRecord> failures;
    std::unordered_set<std::wstring> observedSources;
    bool traversalComplete = true;
};

[[nodiscard]] std::wstring NormalizePath(std::filesystem::path const& value);
void ThrowIfLibraryScanCancelled(
    LibraryScanCancellationCallback const& cancellationCallback,
    char const* detail = "Library scan was cancelled.");
[[nodiscard]] LibraryRootScanResult CollectLibraryRootScan(
    std::filesystem::path const& rootPath,
    LibraryScanCancellationCallback const& cancellationCallback = {});
void ApplyLibraryRootScan(
    sqlite3* db,
    int64_t rootId,
    LibraryRootScanResult const& scanResult);
void ApplyLibraryRootScanInTransaction(
    sqlite3* db,
    int64_t rootId,
    LibraryRootScanResult const& scanResult);
[[nodiscard]] std::vector<TrackedLibraryRootRow> LoadTrackedLibraryRoots(sqlite3* db);
} // namespace Stereo2Spatial::Detail::LibraryStateDatabase::Roots
