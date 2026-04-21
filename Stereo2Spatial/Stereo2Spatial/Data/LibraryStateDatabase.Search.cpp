#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "Shell/Catalog/ShellViewProjection.h"

#include <algorithm>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace LibraryDb = Stereo2Spatial::Detail::LibraryStateDatabase;

using LibraryDb::BindText;
using LibraryDb::ColumnText;
using LibraryDb::ExecuteImmediateTransaction;
using LibraryDb::OpenDatabase;
using LibraryDb::Prepare;
using LibraryDb::StepDone;
using Stereo2Spatial::Sqlite::Execute;

constexpr std::size_t kLibraryTrackSearchGramSize = 3;

constexpr char kLibraryTrackSelectPrefixSql[] =
    "SELECT t.id, t.title, t.artist, t.album_title, t.album_artist, t.track_number, t.duration_ms, t.sample_rate, t.channel_count, t.generation_eligible, "
    "t.has_spatial, t.has_binaural, t.generation_state, t.last_error, t.source_path, t.spatial_path, t.binaural_path, COALESCE(f.error_text, '') "
    "FROM library_tracks t "
    "LEFT JOIN library_scan_failures f ON f.source_path = t.source_path ";

constexpr char kLibraryTrackOrderBySql[] =
    "ORDER BY "
    "CASE WHEN COALESCE(NULLIF(t.album_artist, ''), NULLIF(t.artist, '')) <> '' THEN 0 ELSE 1 END ASC, "
    "COALESCE(NULLIF(t.album_artist, ''), NULLIF(t.artist, ''), t.title) COLLATE NOCASE ASC, "
    "CASE WHEN t.album_title <> '' THEN 0 ELSE 1 END ASC, "
    "t.album_title COLLATE NOCASE ASC, "
    "CASE WHEN t.track_number > 0 THEN 0 ELSE 1 END ASC, "
    "t.track_number ASC, "
    "t.title COLLATE NOCASE ASC, t.id ASC";

std::wstring FormatDuration(int64_t durationMs)
{
    auto const totalSeconds = std::max<int64_t>(0, durationMs / 1000);
    auto const hours = totalSeconds / 3600;
    auto const minutes = (totalSeconds % 3600) / 60;
    auto const seconds = totalSeconds % 60;

    std::wostringstream stream;
    if (hours > 0)
    {
        stream << hours << L':' << std::setw(2) << std::setfill(L'0') << minutes
               << L':' << std::setw(2) << std::setfill(L'0') << seconds;
    }
    else
    {
        stream << minutes << L':' << std::setw(2) << std::setfill(L'0') << seconds;
    }
    return stream.str();
}

std::wstring ChannelSummary(int channelCount)
{
    switch (channelCount)
    {
    case 1:
        return L"mono";
    case 2:
        return L"stereo";
    case 6:
        return L"5.1";
    case 8:
        return L"7.1";
    case 12:
        return L"7.1.4";
    default:
        return std::to_wstring(channelCount) + L" ch";
    }
}

std::wstring SampleRateSummary(int sampleRate)
{
    std::wostringstream stream;
    stream.setf(std::ios::fixed, std::ios::floatfield);
    stream << std::setprecision(sampleRate % 1000 == 0 ? 0 : 1)
           << (static_cast<double>(sampleRate) / 1000.0)
           << L" kHz";
    return stream.str();
}

std::wstring PreferredTrackArtist(std::wstring_view artist, std::wstring_view albumArtist)
{
    if (!artist.empty())
    {
        return std::wstring(artist);
    }

    return std::wstring(albumArtist);
}

std::wstring TrackBrowseSummary(
    std::wstring_view artist,
    std::wstring_view albumTitle,
    int trackNumber)
{
    std::wstring summary;
    if (!artist.empty())
    {
        summary += std::wstring(artist);
    }

    if (!albumTitle.empty())
    {
        if (!summary.empty())
        {
            summary += L" | ";
        }

        summary += std::wstring(albumTitle);
        if (trackNumber > 0)
        {
            summary += L" | Track " + std::to_wstring(trackNumber);
        }
    }
    else if (!summary.empty() && trackNumber > 0)
    {
        summary += L" | Track " + std::to_wstring(trackNumber);
    }

    return summary;
}

std::wstring TrackStatusDisplay(
    std::wstring_view generationState,
    bool hasSpatial,
    bool hasBinaural,
    bool generationEligible)
{
    if (!generationEligible)
    {
        return L"Unsupported";
    }

    if (generationState == L"running")
    {
        return L"Generating";
    }
    if (generationState == L"queued")
    {
        return L"Queued";
    }
    if (generationState == L"failed")
    {
        return L"Failed";
    }
    if (hasSpatial && hasBinaural)
    {
        return L"Spatial + Binaural";
    }
    if (hasSpatial)
    {
        return L"Spatial Only";
    }
    if (hasBinaural)
    {
        return L"Binaural Only";
    }
    return L"Source Only";
}

std::wstring TrackBadgeText(
    std::wstring_view generationState,
    bool hasSpatial,
    bool hasBinaural,
    bool generationEligible)
{
    if (!generationEligible)
    {
        return L"Stereo generation only";
    }

    if (generationState == L"running")
    {
        return L"Working";
    }
    if (generationState == L"queued")
    {
        return L"In queue";
    }
    if (generationState == L"failed")
    {
        return L"Needs retry";
    }
    if (hasSpatial && hasBinaural)
    {
        return L"Ready";
    }
    if (hasSpatial)
    {
        return L"Missing binaural";
    }
    if (hasBinaural)
    {
        return L"Missing spatial";
    }
    return L"Missing spatial + binaural";
}

std::wstring QueueActionLabel(
    std::wstring_view generationState,
    bool hasSpatial,
    bool hasBinaural,
    bool generationEligible)
{
    if (!generationEligible)
    {
        return L"Unsupported";
    }

    if (generationState == L"running")
    {
        return L"Generating";
    }

    if (generationState == L"queued")
    {
        return L"Queued";
    }

    if (hasSpatial && hasBinaural)
    {
        return L"Regenerate";
    }

    if (hasSpatial)
    {
        return L"Queue binaural";
    }

    return L"Queue generation";
}

Stereo2Spatial::LibraryTrackSnapshot ReadLibraryTrackSnapshot(sqlite3_stmt* statement)
{
    auto const trackId = sqlite3_column_int64(statement, 0);
    auto const title = ColumnText(statement, 1);
    auto const artist = ColumnText(statement, 2);
    auto const albumTitle = ColumnText(statement, 3);
    auto const albumArtist = ColumnText(statement, 4);
    auto const trackNumber = sqlite3_column_int(statement, 5);
    auto const durationMs = sqlite3_column_int64(statement, 6);
    auto const sampleRate = sqlite3_column_int(statement, 7);
    auto const channelCount = sqlite3_column_int(statement, 8);
    auto const generationEligible = sqlite3_column_int(statement, 9) != 0;
    auto const hasSpatial = sqlite3_column_int(statement, 10) != 0;
    auto const hasBinaural = sqlite3_column_int(statement, 11) != 0;
    auto const generationState = ColumnText(statement, 12);
    auto const lastError = ColumnText(statement, 13);
    auto const sourcePath = ColumnText(statement, 14);
    auto const spatialPath = ColumnText(statement, 15);
    auto const binauralPath = ColumnText(statement, 16);
    auto const sourceScanError = ColumnText(statement, 17);
    auto const displayArtist = PreferredTrackArtist(artist, albumArtist);

    Stereo2Spatial::LibraryTrackSnapshot track;
    track.trackId = trackId;
    track.title = title;
    track.browseSummary = TrackBrowseSummary(displayArtist, albumTitle, trackNumber);
    track.pathText = sourcePath;
    track.spatialPath = spatialPath;
    track.binauralPath = binauralPath;
    track.artist = displayArtist;
    track.albumTitle = albumTitle;
    track.status = TrackStatusDisplay(generationState, hasSpatial, hasBinaural, generationEligible);
    track.badgeText = TrackBadgeText(generationState, hasSpatial, hasBinaural, generationEligible);
    track.queueActionLabel = QueueActionLabel(generationState, hasSpatial, hasBinaural, generationEligible);
    track.hasSpatial = hasSpatial;
    track.hasBinaural = hasBinaural;
    track.canQueueGeneration =
        generationEligible &&
        sourceScanError.empty() &&
        generationState != L"queued" &&
        generationState != L"running";
    track.summary =
        FormatDuration(durationMs) + L" | " +
        SampleRateSummary(sampleRate) + L" | " +
        ChannelSummary(channelCount);
    if (!lastError.empty() && generationState == L"failed")
    {
        track.summary += L" | " + lastError;
    }
    if (!sourceScanError.empty())
    {
        track.summary += L" | Source issue: " + sourceScanError;
        if (generationState != L"queued" && generationState != L"running")
        {
            track.badgeText = L"Source issue";
            track.queueActionLabel = L"Unavailable";
        }
    }

    return track;
}

std::wstring BuildLibraryTrackSearchIndexText(
    Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
{
    std::wstring combined;
    auto appendSearchIndex =
        [&combined](Stereo2Spatial::LibraryTrackSnapshot const& candidate)
    {
        auto const searchIndex =
            Stereo2Spatial::BuildShellSearchIndex(
                {
                    candidate.title,
                    candidate.browseSummary,
                    candidate.summary,
                    candidate.artist,
                    candidate.albumTitle,
                    candidate.status,
                    candidate.badgeText,
                    candidate.pathText,
                    candidate.queueActionLabel,
                });
        if (searchIndex.empty())
        {
            return;
        }

        if (!combined.empty())
        {
            combined.push_back(L'\n');
        }
        combined.append(searchIndex);
    };

    appendSearchIndex(snapshot);
    for (auto const autoDeleteSpatialArtifactEnabled : {false, true})
    {
        for (auto const autoSkipBinauralArtifactEnabled : {false, true})
        {
            Stereo2Spatial::ShellViewProjectionOptions options;
            options.autoDeleteSpatialArtifactEnabled =
                autoDeleteSpatialArtifactEnabled;
            options.autoSkipBinauralArtifactEnabled =
                autoSkipBinauralArtifactEnabled;
            appendSearchIndex(
                Stereo2Spatial::ApplyLibraryTrackProjectionPolicy(
                    snapshot,
                    options));
        }
    }

    return combined;
}

std::vector<std::wstring> BuildLibraryTrackSearchGrams(
    std::wstring_view normalizedText)
{
    std::vector<std::wstring> grams;
    if (normalizedText.size() < kLibraryTrackSearchGramSize)
    {
        return grams;
    }

    std::unordered_set<std::wstring> uniqueGrams;
    for (size_t index = 0;
         index + kLibraryTrackSearchGramSize <= normalizedText.size();
         ++index)
    {
        uniqueGrams.insert(
            std::wstring(
                normalizedText.substr(index, kLibraryTrackSearchGramSize)));
    }

    grams.reserve(uniqueGrams.size());
    for (auto& gram : uniqueGrams)
    {
        grams.push_back(gram);
    }
    std::sort(grams.begin(), grams.end());
    return grams;
}

std::optional<Stereo2Spatial::LibraryTrackSnapshot> LoadLibraryTrackSnapshotById(
    sqlite3* db,
    int64_t trackId)
{
    auto query = Prepare(
        db,
        (std::string(kLibraryTrackSelectPrefixSql) + "WHERE t.id = ?;").c_str());
    if (sqlite3_bind_int64(query.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    return ReadLibraryTrackSnapshot(query.get());
}

std::vector<Stereo2Spatial::LibraryTrackSnapshot> LoadLibraryTracksRange(
    std::wstring_view stateRootPath,
    std::optional<uint32_t> offset,
    std::optional<uint32_t> limit)
{
    auto db = OpenDatabase(stateRootPath, nullptr);
    std::string sql = std::string(kLibraryTrackSelectPrefixSql) + kLibraryTrackOrderBySql;
    if (offset.has_value() && limit.has_value())
    {
        sql += " LIMIT ? OFFSET ?;";
    }
    else
    {
        sql += ";";
    }

    auto query = Prepare(db.get(), sql.c_str());
    if (offset.has_value() && limit.has_value())
    {
        if (sqlite3_bind_int64(query.get(), 1, static_cast<sqlite3_int64>(*limit)) != SQLITE_OK ||
            sqlite3_bind_int64(query.get(), 2, static_cast<sqlite3_int64>(*offset)) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db.get()));
        }
    }

    std::vector<Stereo2Spatial::LibraryTrackSnapshot> tracks;
    if (limit.has_value())
    {
        tracks.reserve(*limit);
    }
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        tracks.push_back(ReadLibraryTrackSnapshot(query.get()));
    }

    return tracks;
}

bool MatchesProjectedLibraryTrackSearch(
    Stereo2Spatial::LibraryTrackSnapshot const& snapshot,
    Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
    std::wstring_view normalizedSearchQuery)
{
    auto const projectedSnapshot =
        Stereo2Spatial::ApplyLibraryTrackProjectionPolicy(snapshot, projectionOptions);
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(
            {
                projectedSnapshot.title,
                projectedSnapshot.browseSummary,
                projectedSnapshot.summary,
                projectedSnapshot.artist,
                projectedSnapshot.albumTitle,
                projectedSnapshot.status,
                projectedSnapshot.badgeText,
                projectedSnapshot.pathText,
                projectedSnapshot.queueActionLabel,
            }),
        normalizedSearchQuery);
}

std::vector<Stereo2Spatial::LibraryTrackSnapshot> LoadLibraryTracksMatchingRange(
    std::wstring_view stateRootPath,
    Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
    std::optional<uint32_t> offset,
    std::optional<uint32_t> limit,
    size_t* matchCount = nullptr)
{
    auto const normalizedSearchQuery =
        Stereo2Spatial::NormalizeShellSearchText(projectionOptions.searchQuery);
    if (normalizedSearchQuery.empty())
    {
        if (matchCount != nullptr)
        {
            *matchCount = Stereo2Spatial::CountLibraryTracks(stateRootPath);
        }

        return LoadLibraryTracksRange(stateRootPath, offset, limit);
    }

    auto db = OpenDatabase(stateRootPath, nullptr);
    auto const queryUsesSearchGrams =
        normalizedSearchQuery.size() >= kLibraryTrackSearchGramSize;
    auto const searchGrams = queryUsesSearchGrams
                                 ? BuildLibraryTrackSearchGrams(normalizedSearchQuery)
                                 : std::vector<std::wstring>{};
    std::string sql = kLibraryTrackSelectPrefixSql;
    if (queryUsesSearchGrams)
    {
        sql +=
            "LEFT JOIN library_track_search_cache s ON s.track_id = t.id "
            "LEFT JOIN (SELECT track_id FROM library_track_search_grams WHERE gram IN (";
        for (size_t index = 0; index < searchGrams.size(); ++index)
        {
            if (index > 0)
            {
                sql += ", ";
            }
            sql += "?";
        }
        sql +=
            ") GROUP BY track_id HAVING COUNT(*) = ?) g ON g.track_id = t.id "
            "WHERE g.track_id IS NOT NULL OR s.track_id IS NULL OR s.updated_at_ms <> t.updated_at_ms ";
    }
    else
    {
        sql +=
            "LEFT JOIN library_track_search_cache s ON s.track_id = t.id "
            "WHERE instr(COALESCE(s.normalized_text, ''), ?) > 0 "
            "OR s.track_id IS NULL "
            "OR s.updated_at_ms <> t.updated_at_ms ";
    }
    sql += kLibraryTrackOrderBySql;
    sql += ";";

    auto query = Prepare(db.get(), sql.c_str());
    if (queryUsesSearchGrams)
    {
        for (size_t index = 0; index < searchGrams.size(); ++index)
        {
            BindText(query.get(), static_cast<int>(index + 1), searchGrams[index]);
        }
        if (sqlite3_bind_int64(
                query.get(),
                static_cast<int>(searchGrams.size() + 1),
                static_cast<sqlite3_int64>(searchGrams.size())) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db.get()));
        }
    }
    else
    {
        BindText(query.get(), 1, normalizedSearchQuery);
    }

    std::vector<Stereo2Spatial::LibraryTrackSnapshot> tracks;
    if (limit.has_value())
    {
        tracks.reserve(*limit);
    }

    auto const matchOffset = offset.value_or(0);
    size_t totalMatches = 0;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        auto const snapshot = ReadLibraryTrackSnapshot(query.get());
        if (!MatchesProjectedLibraryTrackSearch(snapshot, projectionOptions, normalizedSearchQuery))
        {
            continue;
        }

        if (totalMatches >= matchOffset &&
            (!limit.has_value() || tracks.size() < *limit))
        {
            tracks.push_back(snapshot);
        }

        ++totalMatches;
        if (limit.has_value() &&
            tracks.size() >= *limit &&
            matchCount == nullptr)
        {
            break;
        }
    }

    if (matchCount != nullptr)
    {
        *matchCount = totalMatches;
    }

    return tracks;
}
} // namespace

namespace Stereo2Spatial::Detail::LibraryStateDatabase
{
void RebuildLibraryTrackSearchEntry(sqlite3* db, int64_t trackId)
{
    auto removeCache = Prepare(
        db,
        "DELETE FROM library_track_search_cache WHERE track_id = ?;");
    auto removeGrams = Prepare(
        db,
        "DELETE FROM library_track_search_grams WHERE track_id = ?;");
    if (sqlite3_bind_int64(removeCache.get(), 1, trackId) != SQLITE_OK ||
        sqlite3_bind_int64(removeGrams.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    StepDone(removeCache, db);
    StepDone(removeGrams, db);

    auto const snapshot = LoadLibraryTrackSnapshotById(db, trackId);
    if (!snapshot.has_value())
    {
        return;
    }

    auto const normalizedText = BuildLibraryTrackSearchIndexText(*snapshot);
    auto trackMetadata = Prepare(
        db,
        "SELECT updated_at_ms FROM library_tracks WHERE id = ?;");
    if (sqlite3_bind_int64(trackMetadata.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    if (sqlite3_step(trackMetadata.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("The selected library track could not be found while rebuilding search metadata.");
    }
    auto const updatedAtMs = sqlite3_column_int64(trackMetadata.get(), 0);

    auto upsertCache = Prepare(
        db,
        "INSERT INTO library_track_search_cache(track_id, normalized_text, updated_at_ms) "
        "VALUES(?, ?, ?) "
        "ON CONFLICT(track_id) DO UPDATE SET "
        "normalized_text = excluded.normalized_text, "
        "updated_at_ms = excluded.updated_at_ms;");
    if (sqlite3_bind_int64(upsertCache.get(), 1, trackId) != SQLITE_OK ||
        sqlite3_bind_int64(upsertCache.get(), 3, updatedAtMs) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
    BindText(upsertCache.get(), 2, normalizedText);
    StepDone(upsertCache, db);

    auto const grams = BuildLibraryTrackSearchGrams(normalizedText);
    if (grams.empty())
    {
        return;
    }

    auto insertGram = Prepare(
        db,
        "INSERT INTO library_track_search_grams(track_id, gram) VALUES(?, ?);");
    for (auto const& gram : grams)
    {
        sqlite3_reset(insertGram.get());
        sqlite3_clear_bindings(insertGram.get());
        if (sqlite3_bind_int64(insertGram.get(), 1, trackId) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        BindText(insertGram.get(), 2, gram);
        StepDone(insertGram, db);
    }
}

void RebuildLibraryTrackSearchEntriesForRoot(sqlite3* db, int64_t rootId)
{
    auto query = Prepare(
        db,
        "SELECT id FROM library_tracks WHERE root_id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, rootId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    std::vector<int64_t> trackIds;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        trackIds.push_back(sqlite3_column_int64(query.get(), 0));
    }

    for (auto const trackId : trackIds)
    {
        RebuildLibraryTrackSearchEntry(db, trackId);
    }
}

void RebuildAllLibraryTrackSearchEntries(sqlite3* db)
{
    auto query = Prepare(db, "SELECT id FROM library_tracks;");
    std::vector<int64_t> trackIds;
    while (sqlite3_step(query.get()) == SQLITE_ROW)
    {
        trackIds.push_back(sqlite3_column_int64(query.get(), 0));
    }

    Execute(db, "DELETE FROM library_track_search_cache;");
    Execute(db, "DELETE FROM library_track_search_grams;");
    for (auto const trackId : trackIds)
    {
        RebuildLibraryTrackSearchEntry(db, trackId);
    }
}
} // namespace Stereo2Spatial::Detail::LibraryStateDatabase

namespace Stereo2Spatial
{
size_t CountLibraryTracks(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(db.get(), "SELECT COUNT(*) FROM library_tracks;");
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return 0;
    }

    return static_cast<size_t>(sqlite3_column_int64(query.get(), 0));
}

std::vector<LibraryTrackSnapshot> LoadLibraryTracks(std::wstring_view stateRootPath)
{
    return LoadLibraryTracksRange(stateRootPath, std::nullopt, std::nullopt);
}

size_t CountLibraryTracksMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled)
{
    ShellViewProjectionOptions projectionOptions;
    projectionOptions.searchQuery = std::wstring(searchQuery);
    projectionOptions.autoDeleteSpatialArtifactEnabled = autoDeleteSpatialArtifactEnabled;
    projectionOptions.autoSkipBinauralArtifactEnabled = autoSkipBinauralArtifactEnabled;

    size_t matchCount = 0;
    auto ignored = LoadLibraryTracksMatchingRange(
        stateRootPath,
        projectionOptions,
        0,
        0,
        &matchCount);
    (void)ignored;
    return matchCount;
}

std::vector<LibraryTrackSnapshot> LoadLibraryTracksMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled)
{
    ShellViewProjectionOptions projectionOptions;
    projectionOptions.searchQuery = std::wstring(searchQuery);
    projectionOptions.autoDeleteSpatialArtifactEnabled = autoDeleteSpatialArtifactEnabled;
    projectionOptions.autoSkipBinauralArtifactEnabled = autoSkipBinauralArtifactEnabled;
    return LoadLibraryTracksMatchingRange(
        stateRootPath,
        projectionOptions,
        std::nullopt,
        std::nullopt);
}

std::vector<LibraryTrackSnapshot> LoadLibraryTracksPage(
    std::wstring_view stateRootPath,
    uint32_t offset,
    uint32_t limit)
{
    if (limit == 0)
    {
        return {};
    }

    return LoadLibraryTracksRange(stateRootPath, offset, limit);
}

std::vector<LibraryTrackSnapshot> LoadLibraryTracksMatchingPage(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    uint32_t offset,
    uint32_t limit)
{
    if (limit == 0)
    {
        return {};
    }

    ShellViewProjectionOptions projectionOptions;
    projectionOptions.searchQuery = std::wstring(searchQuery);
    projectionOptions.autoDeleteSpatialArtifactEnabled = autoDeleteSpatialArtifactEnabled;
    projectionOptions.autoSkipBinauralArtifactEnabled = autoSkipBinauralArtifactEnabled;
    return LoadLibraryTracksMatchingRange(
        stateRootPath,
        projectionOptions,
        offset,
        limit);
}

void RefreshLibraryTrackSearchEntry(
    std::wstring_view stateRootPath,
    int64_t trackId)
{
    if (trackId == 0)
    {
        return;
    }

    auto db = OpenDatabase(stateRootPath);
    ExecuteImmediateTransaction(
        db.get(),
        [&]
        {
            LibraryDb::RebuildLibraryTrackSearchEntry(db.get(), trackId);
        });
}

std::optional<LibraryTrackSnapshot> LoadLibraryTrack(std::wstring_view stateRootPath, int64_t trackId)
{
    if (trackId == 0)
    {
        return std::nullopt;
    }

    auto db = OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT t.id, t.title, t.artist, t.album_title, t.album_artist, t.track_number, t.duration_ms, t.sample_rate, t.channel_count, t.generation_eligible, "
        "t.has_spatial, t.has_binaural, t.generation_state, t.last_error, t.source_path, t.spatial_path, t.binaural_path, COALESCE(f.error_text, '') "
        "FROM library_tracks t "
        "LEFT JOIN library_scan_failures f ON f.source_path = t.source_path "
        "WHERE t.id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    return ReadLibraryTrackSnapshot(query.get());
}
} // namespace Stereo2Spatial
