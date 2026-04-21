#include "Shell/Catalog/ShellViewProjection.Internal.h"

namespace Stereo2Spatial
{
ShellViewProjectedSnapshot BuildShellViewProjection(
    ShellDataSnapshot const& snapshot,
    ShellViewProjectionOptions const& options)
{
    auto const searchQuery = NormalizeShellSearchText(options.searchQuery);

    ShellViewProjectedSnapshot projected;
    projected.libraryRoots = Detail::ShellViewProjection::BuildProjectedLibraryRootsCore(
        snapshot.libraryRoots,
        searchQuery);
    projected.libraryTracks = Detail::ShellViewProjection::BuildProjectedLibraryTracksCore(
        snapshot.libraryTracks,
        options,
        searchQuery);
    projected.libraryQueue = Detail::ShellViewProjection::BuildProjectedLibraryQueueCore(
        snapshot.libraryQueue,
        searchQuery);
    projected.historyJobs = Detail::ShellViewProjection::BuildProjectedHistoryJobsCore(
        snapshot.historyJobs,
        searchQuery);
    projected.modelInventory = Detail::ShellViewProjection::BuildProjectedModelInventoryCore(
        snapshot.modelInventory,
        searchQuery);
    return projected;
}
} // namespace Stereo2Spatial
