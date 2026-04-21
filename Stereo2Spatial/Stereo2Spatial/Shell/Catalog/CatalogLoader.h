#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "Data/LibraryStateDatabase.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"
#include "Shell/Catalog/ShellViewProjection.h"

namespace Stereo2Spatial
{
struct ShellSnapshotRefreshRequest
{
    std::wstring stateRootPath;
    std::wstring selectedModelPathHint;
    ShellDataLoadOptions loadOptions;
    ShellViewProjectionOptions projectionOptions;
};

struct ShellSnapshotRefreshResult
{
    ShellDataSnapshot snapshot;
    ShellViewProjectedSnapshot projectedSnapshot;
};

struct ShellLibraryTrackPageResult
{
    size_t totalCount = 0;
    std::vector<LibraryTrackSnapshot> tracks;
};

struct ShellHistoryJobPageResult
{
    size_t totalCount = 0;
    std::vector<HistoryJobSnapshot> historyJobs;
};

class ShellCatalogLoader
{
  public:
    static ShellSnapshotRefreshResult LoadSnapshot(
        ShellSnapshotRefreshRequest const& request);
    static ShellViewProjectedSnapshot ReprojectSnapshot(
        ShellDataSnapshot const& snapshot,
        ShellViewProjectionOptions const& projectionOptions);
    static ShellLibraryTrackPageResult LoadLibraryTrackPage(
        std::wstring_view stateRootPath,
        ShellViewProjectionOptions const& projectionOptions,
        uint32_t offset,
        uint32_t limit);
    static ShellHistoryJobPageResult LoadHistoryJobPage(
        std::wstring_view stateRootPath,
        std::wstring_view searchQuery,
        uint32_t offset,
        uint32_t limit);
};
} // namespace Stereo2Spatial
