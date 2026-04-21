#pragma once

namespace Stereo2Spatial
{
enum class ShellSnapshotPublicationKind
{
    FullStable,
    FullProjection,
    ProjectedLibraryTracks,
    ProjectedLibraryQueue,
    ProjectedHistoryJobs,
};

struct ShellSnapshotPublicationPlan
{
    bool restoreSelections = false;
    bool raiseSnapshotPropertyChanges = false;
    bool raiseProjectionPropertyChanges = false;
    bool raiseLibraryTrackCollectionProperty = false;
    bool raiseLibraryTrackStateProperties = false;
    bool raiseLibraryQueueCollectionProperty = false;
    bool raiseLibraryQueueStateProperties = false;
    bool raiseHistoryCollectionProperty = false;
    bool raiseHistoryStateProperties = false;
    bool raiseLibraryPropertyChanges = false;
    bool raisePlaybackPropertyChanges = false;
    bool raiseGenerationPropertyChanges = false;
    bool scheduleLibraryTrackContinuation = false;
    bool scheduleHistoryContinuation = false;
};

inline ShellSnapshotPublicationPlan BuildShellSnapshotPublicationPlan(
    ShellSnapshotPublicationKind const kind) noexcept
{
    switch (kind)
    {
    case ShellSnapshotPublicationKind::FullStable:
        return ShellSnapshotPublicationPlan{
            .restoreSelections = true,
            .raiseSnapshotPropertyChanges = true,
        };
    case ShellSnapshotPublicationKind::FullProjection:
        return ShellSnapshotPublicationPlan{
            .restoreSelections = true,
            .raiseProjectionPropertyChanges = true,
        };
    case ShellSnapshotPublicationKind::ProjectedLibraryTracks:
        return ShellSnapshotPublicationPlan{
            .restoreSelections = true,
            .raiseLibraryTrackCollectionProperty = true,
            .raiseLibraryTrackStateProperties = true,
            .raiseLibraryPropertyChanges = true,
            .scheduleLibraryTrackContinuation = true,
        };
    case ShellSnapshotPublicationKind::ProjectedLibraryQueue:
        return ShellSnapshotPublicationPlan{
            .raiseLibraryQueueCollectionProperty = true,
            .raiseLibraryQueueStateProperties = true,
        };
    case ShellSnapshotPublicationKind::ProjectedHistoryJobs:
        return ShellSnapshotPublicationPlan{
            .raiseHistoryCollectionProperty = true,
            .raiseHistoryStateProperties = true,
            .scheduleHistoryContinuation = true,
        };
    }

    return {};
}
} // namespace Stereo2Spatial
