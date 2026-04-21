#include "LibraryStateDatabase.h"

#include "LibraryStateDatabase.Internal.h"
#include "Infrastructure/PathSecurity.h"

#include <filesystem>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;

using Stereo2Spatial::Sqlite::BindText;
using Stereo2Spatial::Sqlite::ColumnText;
using Stereo2Spatial::Sqlite::Prepare;
using Stereo2Spatial::Sqlite::StepDone;

std::wstring NormalizePath(fs::path const& value)
{
    return value.lexically_normal().native();
}

bool IsWithinRoot(fs::path const& candidate, fs::path const& root)
{
    return ::Stereo2Spatial::IsSameOrDescendantPath(candidate, root);
}
} // namespace

namespace Stereo2Spatial
{
void DeleteLibraryTrackArtifacts(
    std::wstring_view stateRootPath,
    int64_t trackId,
    bool deleteSpatialArtifact,
    bool deleteBinauralArtifact)
{
    if (trackId == 0)
    {
        throw std::runtime_error("The selected library track is invalid.");
    }

    if (!deleteSpatialArtifact && !deleteBinauralArtifact)
    {
        return;
    }

    auto db = Detail::LibraryStateDatabase::OpenDatabase(stateRootPath);
    auto query = Prepare(
        db.get(),
        "SELECT output_root, spatial_path, binaural_path, generation_state "
        "FROM library_tracks WHERE id = ?;");
    if (sqlite3_bind_int64(query.get(), 1, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_step(query.get()) != SQLITE_ROW)
    {
        throw std::runtime_error("The selected library track could not be found.");
    }

    auto const outputRoot = fs::path(ColumnText(query.get(), 0));
    auto spatialPath = fs::path(ColumnText(query.get(), 1));
    auto binauralPath = fs::path(ColumnText(query.get(), 2));
    auto const generationState = ColumnText(query.get(), 3);
    if (generationState == L"queued" || generationState == L"running")
    {
        throw std::runtime_error("Finish or cancel active generation before deleting files for this track.");
    }

    std::error_code error;
    if (deleteSpatialArtifact && !spatialPath.empty())
    {
        if (!IsWithinRoot(spatialPath, outputRoot))
        {
            throw std::runtime_error("The stored spatial artifact path is outside the managed output root.");
        }

        if (fs::exists(spatialPath, error))
        {
            fs::remove(spatialPath, error);
            if (error)
            {
                throw std::runtime_error("Failed to delete the 7.1.4 artifact from the library output folder.");
            }
        }
        spatialPath.clear();
        error.clear();
    }

    if (deleteBinauralArtifact && !binauralPath.empty())
    {
        if (!IsWithinRoot(binauralPath, outputRoot))
        {
            throw std::runtime_error("The stored binaural artifact path is outside the managed output root.");
        }

        if (fs::exists(binauralPath, error))
        {
            fs::remove(binauralPath, error);
            if (error)
            {
                throw std::runtime_error("Failed to delete the binaural artifact from the library output folder.");
            }
        }
        binauralPath.clear();
        error.clear();
    }

    auto const hasSpatial = !spatialPath.empty() && fs::exists(spatialPath, error);
    error.clear();
    auto const hasBinaural = !binauralPath.empty() && fs::exists(binauralPath, error);
    error.clear();

    if (!outputRoot.empty() && fs::is_directory(outputRoot, error) && fs::is_empty(outputRoot, error))
    {
        error.clear();
        fs::remove(outputRoot, error);
        error.clear();
    }

    auto const nowMs = Detail::LibraryStateDatabase::CurrentTimeMs();
    auto updateTrack = Prepare(
        db.get(),
        "UPDATE library_tracks SET "
        "spatial_path = ?, binaural_path = ?, has_spatial = ?, has_binaural = ?, "
        "generation_state = ?, last_error = '', updated_at_ms = ? "
        "WHERE id = ?;");
    BindText(updateTrack.get(), 1, hasSpatial ? NormalizePath(spatialPath) : std::wstring{});
    BindText(updateTrack.get(), 2, hasBinaural ? NormalizePath(binauralPath) : std::wstring{});
    if (sqlite3_bind_int(updateTrack.get(), 3, hasSpatial ? 1 : 0) != SQLITE_OK ||
        sqlite3_bind_int(updateTrack.get(), 4, hasBinaural ? 1 : 0) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    BindText(
        updateTrack.get(),
        5,
        Detail::LibraryStateDatabase::TrackGenerationStateForOutputs(hasSpatial, hasBinaural));
    if (sqlite3_bind_int64(updateTrack.get(), 6, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(updateTrack.get(), 7, trackId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    StepDone(updateTrack, db.get());
    Detail::LibraryStateDatabase::RebuildLibraryTrackSearchEntry(db.get(), trackId);
}
} // namespace Stereo2Spatial
