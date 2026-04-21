#pragma once

#include "Shell/Catalog/ShellViewProjection.h"

#include <initializer_list>

namespace Stereo2Spatial::Detail::ShellViewProjection
{
inline bool MatchesProjectedSearch(
    std::wstring_view const searchQuery,
    std::initializer_list<std::wstring_view> const fields)
{
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(fields),
        searchQuery);
}

std::vector<LibraryRootSnapshot> BuildProjectedLibraryRootsCore(
    std::vector<LibraryRootSnapshot> const& libraryRoots,
    std::wstring_view searchQuery);

std::vector<LibraryTrackSnapshot> BuildProjectedLibraryTracksCore(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    ShellViewProjectionOptions const& options,
    std::wstring_view searchQuery);

std::vector<LibraryQueueSnapshot> BuildProjectedLibraryQueueCore(
    std::vector<LibraryQueueSnapshot> const& libraryQueue,
    std::wstring_view searchQuery);

std::vector<HistoryJobSnapshot> BuildProjectedHistoryJobsCore(
    std::vector<HistoryJobSnapshot> const& historyJobs,
    std::wstring_view searchQuery);

std::vector<ModelInventorySnapshot> BuildProjectedModelInventoryCore(
    std::vector<ModelInventorySnapshot> const& modelInventory,
    std::wstring_view searchQuery);
} // namespace Stereo2Spatial::Detail::ShellViewProjection
