#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Data/GenerationHistoryDatabase.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"
#include "Shell/Catalog/ShellViewProjection.h"

namespace Stereo2Spatial
{
enum class ShellSnapshotProjectionUpdateResult
{
    NoVisibleChange,
    UpdatedInPlace,
    RequiresRefresh,
};

class ShellSnapshotState
{
  public:
    ShellDataSnapshot& LatestSnapshot() noexcept;
    ShellDataSnapshot const& LatestSnapshot() const noexcept;

    ShellViewProjectedSnapshot& ProjectedSnapshot() noexcept;
    ShellViewProjectedSnapshot const& ProjectedSnapshot() const noexcept;

    uint64_t& Version() noexcept;
    uint64_t Version() const noexcept;

    bool& HasLoadedSnapshot() noexcept;
    bool HasLoadedSnapshot() const noexcept;

    void ApplyLoadedSnapshot(
        ShellDataSnapshot snapshot,
        ShellViewProjectedSnapshot projectedSnapshot);
    void ApplyProjectedSnapshot(ShellViewProjectedSnapshot projectedSnapshot);

    void AppendLibraryTrackPage(
        std::vector<LibraryTrackSnapshot> loadedTracks,
        size_t totalCount);
    void AppendHistoryJobPage(
        std::vector<HistoryJobSnapshot> historySnapshots,
        size_t totalCount);
    void UpsertLibraryTrackSnapshot(LibraryTrackSnapshot const& snapshot);
    void ReplaceLibraryQueue(std::vector<LibraryQueueSnapshot> queueSnapshots);
    void ReplaceHistoryJobs(
        std::vector<HistoryJobSnapshot> historySnapshots,
        size_t totalCount,
        bool fullyLoaded);
    ShellSnapshotProjectionUpdateResult UpdateLibraryQueueItemState(
        int64_t queueJobId,
        std::wstring_view summary,
        std::wstring_view status,
        bool canPrioritize,
        bool canCancel,
        bool canRetry,
        bool canRemove,
        std::wstring_view searchQuery);
    ShellSnapshotProjectionUpdateResult UpdateLibraryQueueItemSummary(
        int64_t queueJobId,
        std::wstring_view summary,
        std::wstring_view searchQuery);
    ShellSnapshotProjectionUpdateResult UpdateProjectedLibraryTrack(
        LibraryTrackSnapshot const& snapshot,
        ShellViewProjectionOptions const& projectionOptions);
    ShellSnapshotProjectionUpdateResult UpdateProjectedLibraryTracks(
        std::vector<LibraryTrackSnapshot> const& snapshots,
        ShellViewProjectionOptions const& projectionOptions);

    size_t TotalProjectedLibraryTrackCount(bool searchActive) const noexcept;
    size_t TotalProjectedHistoryJobCount(bool searchActive) const noexcept;

    static std::vector<HistoryJobSnapshot> ConvertHistoryJobEntries(
        std::vector<GenerationHistoryDatabase::HistoryEntry> const& historyEntries);

  private:
    ShellDataSnapshot m_latestSnapshot;
    ShellViewProjectedSnapshot m_projectedSnapshot;
    uint64_t m_version = 0;
    bool m_hasLoadedSnapshot = false;
};
} // namespace Stereo2Spatial
