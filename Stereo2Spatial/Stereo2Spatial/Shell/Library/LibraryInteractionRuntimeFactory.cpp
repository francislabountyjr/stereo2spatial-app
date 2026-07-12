#include "pch.h"

#include "Shell/Library/LibraryInteractionRuntimeFactory.h"

namespace Stereo2Spatial
{
ShellLibraryInteractionContext BuildShellLibraryInteractionContext(
    ShellLibraryInteractionRuntimeServices const& services)
{
    return ShellLibraryInteractionContext{
        .hasLibraryTracks = services.hasLibraryTracks,
        .librarySearchActive = services.librarySearchActive,
        .latestLibraryTrackTotalCount = services.latestLibraryTrackTotalCount,
        .totalProjectedLibraryTrackCount = services.totalProjectedLibraryTrackCount,
        .ensureLibraryTracksLoadedAsync = services.ensureLibraryTracksLoadedAsync,
        .ensureLibraryTrackVisibleCount = services.ensureLibraryTrackVisibleCount,
        .selectAllVisibleLibraryTracks = services.selectAllVisibleLibraryTracks,
        .clearLibraryTrackSelection = services.clearLibraryTrackSelection,
        .queueLibraryTrackGeneration = services.queueLibraryTrackGeneration,
        .queueLibraryTrackGenerationWithOverrides = services.queueLibraryTrackGenerationWithOverrides,
        .removeLibraryRoot = services.removeLibraryRoot,
        .queueSelectedLibraryTracks = services.queueSelectedLibraryTracks,
        .queueSelectedLibraryTracksWithOverrides = services.queueSelectedLibraryTracksWithOverrides,
        .deleteSelectedLibraryArtifacts = services.deleteSelectedLibraryArtifacts,
        .modifyLibraryQueueJob = services.modifyLibraryQueueJob,
        .removeHistoryJob = services.removeHistoryJob,
        .clearHistory = services.clearHistory,
        .updateActionSummary = services.updateActionSummary,
        .reportUnexpectedAsyncFailure = services.reportUnexpectedAsyncFailure,
    };
}
} // namespace Stereo2Spatial
