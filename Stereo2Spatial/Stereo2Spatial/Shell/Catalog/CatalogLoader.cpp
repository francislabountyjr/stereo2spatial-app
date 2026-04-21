#include "Shell/Catalog/CatalogLoader.h"

#include "Data/GenerationHistoryDatabase.h"

#include <utility>

namespace
{
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;

std::vector<Stereo2Spatial::HistoryJobSnapshot> ConvertHistoryJobEntries(
    std::vector<HistoryDb::HistoryEntry> const& historyEntries)
{
    std::vector<Stereo2Spatial::HistoryJobSnapshot> snapshots;
    snapshots.reserve(historyEntries.size());
    for (auto const& entry : historyEntries)
    {
        Stereo2Spatial::HistoryJobSnapshot snapshot;
        snapshot.jobId = entry.jobId;
        snapshot.title = entry.title;
        snapshot.summary = entry.summary;
        snapshot.status = entry.status;
        snapshot.pathText = entry.pathText;
        snapshot.artifactSummary = entry.artifactSummary;
        snapshot.inferenceSummary = entry.inferenceSummary;
        snapshots.push_back(std::move(snapshot));
    }

    return snapshots;
}
} // namespace

namespace Stereo2Spatial
{
ShellLibraryTrackPageResult ShellCatalogLoader::LoadLibraryTrackPage(
    std::wstring_view const stateRootPath,
    ShellViewProjectionOptions const& projectionOptions,
    uint32_t const offset,
    uint32_t const limit)
{
    ShellLibraryTrackPageResult result;
    auto const searchActive = !projectionOptions.searchQuery.empty();
    result.totalCount = searchActive
                            ? CountLibraryTracksMatching(
                                  stateRootPath,
                                  projectionOptions.searchQuery,
                                  projectionOptions.autoDeleteSpatialArtifactEnabled,
                                  projectionOptions.autoSkipBinauralArtifactEnabled)
                            : CountLibraryTracks(stateRootPath);
    result.tracks = searchActive
                        ? LoadLibraryTracksMatchingPage(
                              stateRootPath,
                              projectionOptions.searchQuery,
                              projectionOptions.autoDeleteSpatialArtifactEnabled,
                              projectionOptions.autoSkipBinauralArtifactEnabled,
                              offset,
                              limit)
                        : LoadLibraryTracksPage(stateRootPath, offset, limit);
    return result;
}

ShellHistoryJobPageResult ShellCatalogLoader::LoadHistoryJobPage(
    std::wstring_view const stateRootPath,
    std::wstring_view const searchQuery,
    uint32_t const offset,
    uint32_t const limit)
{
    ShellHistoryJobPageResult result;
    auto const searchActive = !searchQuery.empty();
    result.totalCount = searchActive
                            ? HistoryDb::CountHistoryMatching(stateRootPath, searchQuery)
                            : HistoryDb::CountHistory(stateRootPath);
    result.historyJobs = ConvertHistoryJobEntries(
        searchActive
            ? HistoryDb::LoadHistoryMatchingPage(stateRootPath, searchQuery, offset, limit)
            : HistoryDb::LoadHistoryPage(stateRootPath, offset, limit));
    return result;
}
} // namespace Stereo2Spatial
