#pragma once

#include "Shell/Infrastructure/ShellSelectionRestore.h"
#include "Shell/Snapshot/SnapshotPublicationPlan.h"
#include "Shell/Snapshot/SnapshotState.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct ShellSnapshotPublicationOperationState
{
    bool applyingSnapshot = false;
};

struct ShellSelectionRestoreCommandContext
{
    std::function<std::vector<int64_t>()> visibleLibraryTrackIds;
    std::function<std::vector<int64_t>()> selectedLibraryTrackIds;
    std::function<int64_t()> selectedLibraryTrackId;
    std::function<std::vector<std::wstring>()> visibleModelPaths;
    std::function<std::wstring()> selectedModelPath;
    std::function<bool(std::wstring_view left, std::wstring_view right)> pathMatches;
    std::function<void(
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<uint32_t> selectedLibraryTrackIndices,
        std::vector<int64_t> selectedLibraryTrackIds)>
        applyLibraryTrackSelection;
    std::function<void(std::optional<uint32_t> selectedModelIndex)> applyModelSelection;
};

struct ShellSnapshotPublicationCommandContext
{
    ShellSnapshotPublicationOperationState& operationState;
    ShellSnapshotState& snapshotState;
    std::function<void(std::vector<LibraryRootSnapshot> const& libraryRoots)> reconcileLibraryRootsView;
    std::function<void(std::vector<LibraryTrackSnapshot> const& libraryTracks)> reconcileLibraryTracksView;
    std::function<void(std::vector<LibraryQueueSnapshot> const& libraryQueue)> reconcileLibraryQueueView;
    std::function<void(std::vector<HistoryJobSnapshot> const& historyJobs)> reconcileHistoryJobsView;
    std::function<void(std::vector<ModelInventorySnapshot> const& modelInventory)> reconcileModelInventoryView;
    std::function<void()> restoreSelectionsFromSnapshot;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> raiseSnapshotPropertyChanges;
    std::function<void()> raiseProjectionPropertyChanges;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raisePlaybackPropertyChanges;
    std::function<void()> raiseGenerationPropertyChanges;
    std::function<void()> scheduleLibraryTrackContinuation;
    std::function<void()> scheduleHistoryContinuation;
};

void ExecuteRestoreSelectionsFromSnapshot(
    ShellSelectionRestoreCommandContext const& context);
void ExecuteApplySnapshotPublicationPlan(
    ShellSnapshotPublicationCommandContext const& context,
    ShellSnapshotPublicationPlan const& plan);
void ExecutePublishSnapshotCommand(
    ShellSnapshotPublicationCommandContext const& context,
    bool raiseStablePropertyChanges);
} // namespace Stereo2Spatial
