#include "Shell/Snapshot/SnapshotState.h"

#include <algorithm>
#include <utility>

namespace
{
bool MatchesLibraryTrackSnapshot(
    Stereo2Spatial::LibraryTrackSnapshot const& left,
    Stereo2Spatial::LibraryTrackSnapshot const& right)
{
    return left.trackId == right.trackId &&
           left.title == right.title &&
           left.browseSummary == right.browseSummary &&
           left.summary == right.summary &&
           left.status == right.status &&
           left.badgeText == right.badgeText &&
           left.pathText == right.pathText &&
           left.spatialPath == right.spatialPath &&
           left.binauralPath == right.binauralPath &&
           left.artist == right.artist &&
           left.albumTitle == right.albumTitle &&
           left.queueActionLabel == right.queueActionLabel &&
           left.hasSpatial == right.hasSpatial &&
           left.hasBinaural == right.hasBinaural &&
           left.canQueueGeneration == right.canQueueGeneration;
}

bool UpsertLibraryTrackSnapshotEntry(
    std::vector<Stereo2Spatial::LibraryTrackSnapshot>& snapshots,
    Stereo2Spatial::LibraryTrackSnapshot const& snapshot)
{
    auto const existing = std::find_if(
        snapshots.begin(),
        snapshots.end(),
        [&](Stereo2Spatial::LibraryTrackSnapshot const& current)
        {
            return current.trackId == snapshot.trackId;
        });
    if (existing == snapshots.end())
    {
        snapshots.push_back(snapshot);
        return true;
    }

    if (MatchesLibraryTrackSnapshot(*existing, snapshot))
    {
        return false;
    }

    *existing = snapshot;
    return true;
}

bool MatchesLibraryQueueSearch(
    Stereo2Spatial::LibraryQueueSnapshot const& snapshot,
    std::wstring_view const searchQuery)
{
    auto const normalizedSearchQuery = Stereo2Spatial::NormalizeShellSearchText(searchQuery);
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(
            {snapshot.title, snapshot.summary, snapshot.status, snapshot.pathText}),
        normalizedSearchQuery);
}

bool MatchesProjectedLibraryTrackSearch(
    Stereo2Spatial::LibraryTrackSnapshot const& snapshot,
    std::wstring_view const searchQuery)
{
    auto const normalizedSearchQuery = Stereo2Spatial::NormalizeShellSearchText(searchQuery);
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(
            {
                snapshot.title,
                snapshot.browseSummary,
                snapshot.summary,
                snapshot.artist,
                snapshot.albumTitle,
                snapshot.status,
                snapshot.badgeText,
                snapshot.pathText,
                snapshot.queueActionLabel,
            }),
        normalizedSearchQuery);
}
} // namespace

namespace Stereo2Spatial
{
ShellDataSnapshot& ShellSnapshotState::LatestSnapshot() noexcept
{
    return m_latestSnapshot;
}

ShellDataSnapshot const& ShellSnapshotState::LatestSnapshot() const noexcept
{
    return m_latestSnapshot;
}

ShellViewProjectedSnapshot& ShellSnapshotState::ProjectedSnapshot() noexcept
{
    return m_projectedSnapshot;
}

ShellViewProjectedSnapshot const& ShellSnapshotState::ProjectedSnapshot() const noexcept
{
    return m_projectedSnapshot;
}

uint64_t& ShellSnapshotState::Version() noexcept
{
    return m_version;
}

uint64_t ShellSnapshotState::Version() const noexcept
{
    return m_version;
}

bool& ShellSnapshotState::HasLoadedSnapshot() noexcept
{
    return m_hasLoadedSnapshot;
}

bool ShellSnapshotState::HasLoadedSnapshot() const noexcept
{
    return m_hasLoadedSnapshot;
}

void ShellSnapshotState::ApplyLoadedSnapshot(
    ShellDataSnapshot snapshot,
    ShellViewProjectedSnapshot projectedSnapshot)
{
    m_latestSnapshot = std::move(snapshot);
    m_projectedSnapshot = std::move(projectedSnapshot);
    ++m_version;
    m_hasLoadedSnapshot = true;
}

void ShellSnapshotState::ApplyProjectedSnapshot(ShellViewProjectedSnapshot projectedSnapshot)
{
    m_projectedSnapshot = std::move(projectedSnapshot);
}

void ShellSnapshotState::AppendLibraryTrackPage(
    std::vector<LibraryTrackSnapshot> loadedTracks,
    size_t const totalCount)
{
    m_latestSnapshot.libraryTrackTotalCount = totalCount;
    m_latestSnapshot.libraryTracksFullyLoaded =
        m_latestSnapshot.libraryTracks.size() + loadedTracks.size() >= totalCount;
    if (loadedTracks.empty())
    {
        return;
    }

    m_latestSnapshot.libraryTracks.insert(
        m_latestSnapshot.libraryTracks.end(),
        std::make_move_iterator(loadedTracks.begin()),
        std::make_move_iterator(loadedTracks.end()));
    ++m_version;
}

void ShellSnapshotState::AppendHistoryJobPage(
    std::vector<HistoryJobSnapshot> historySnapshots,
    size_t const totalCount)
{
    m_latestSnapshot.historyJobTotalCount = totalCount;
    m_latestSnapshot.historyJobsFullyLoaded =
        m_latestSnapshot.historyJobs.size() + historySnapshots.size() >= totalCount;
    if (historySnapshots.empty())
    {
        return;
    }

    m_latestSnapshot.historyJobs.insert(
        m_latestSnapshot.historyJobs.end(),
        std::make_move_iterator(historySnapshots.begin()),
        std::make_move_iterator(historySnapshots.end()));
    ++m_version;
}

void ShellSnapshotState::UpsertLibraryTrackSnapshot(LibraryTrackSnapshot const& snapshot)
{
    if (UpsertLibraryTrackSnapshotEntry(m_latestSnapshot.libraryTracks, snapshot))
    {
        ++m_version;
    }
}

void ShellSnapshotState::ReplaceLibraryQueue(std::vector<LibraryQueueSnapshot> queueSnapshots)
{
    m_latestSnapshot.libraryQueue = std::move(queueSnapshots);
    ++m_version;
}

void ShellSnapshotState::ReplaceHistoryJobs(
    std::vector<HistoryJobSnapshot> historySnapshots,
    size_t const totalCount,
    bool const fullyLoaded)
{
    m_latestSnapshot.historyJobTotalCount = totalCount;
    m_latestSnapshot.historyJobsFullyLoaded = fullyLoaded;
    m_latestSnapshot.historyJobs = std::move(historySnapshots);
    ++m_version;
}

ShellSnapshotProjectionUpdateResult ShellSnapshotState::UpdateLibraryQueueItemState(
    int64_t const queueJobId,
    std::wstring_view const summary,
    std::wstring_view const status,
    bool const canPrioritize,
    bool const canCancel,
    bool const canRetry,
    bool const canRemove,
    std::wstring_view const searchQuery)
{
    auto const searchActive = !NormalizeShellSearchText(searchQuery).empty();
    for (auto& snapshot : m_latestSnapshot.libraryQueue)
    {
        if (snapshot.queueJobId != queueJobId)
        {
            continue;
        }

        auto const matchedBefore = !searchActive || MatchesLibraryQueueSearch(snapshot, searchQuery);
        auto const changed =
            snapshot.summary != summary ||
            snapshot.status != status ||
            snapshot.canPrioritize != canPrioritize ||
            snapshot.canCancel != canCancel ||
            snapshot.canRetry != canRetry ||
            snapshot.canRemove != canRemove;
        snapshot.summary = summary;
        snapshot.status = status;
        snapshot.canPrioritize = canPrioritize;
        snapshot.canCancel = canCancel;
        snapshot.canRetry = canRetry;
        snapshot.canRemove = canRemove;
        if (changed)
        {
            ++m_version;
        }

        auto const matchedAfter = !searchActive || MatchesLibraryQueueSearch(snapshot, searchQuery);
        if (searchActive && matchedBefore != matchedAfter)
        {
            return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
        }

        if (searchActive && !matchedAfter)
        {
            return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
        }

        for (auto& projectedSnapshot : m_projectedSnapshot.libraryQueue)
        {
            if (projectedSnapshot.queueJobId != queueJobId)
            {
                continue;
            }

            auto const projectedChanged =
                projectedSnapshot.summary != summary ||
                projectedSnapshot.status != status ||
                projectedSnapshot.canPrioritize != canPrioritize ||
                projectedSnapshot.canCancel != canCancel ||
                projectedSnapshot.canRetry != canRetry ||
                projectedSnapshot.canRemove != canRemove;
            projectedSnapshot.summary = summary;
            projectedSnapshot.status = status;
            projectedSnapshot.canPrioritize = canPrioritize;
            projectedSnapshot.canCancel = canCancel;
            projectedSnapshot.canRetry = canRetry;
            projectedSnapshot.canRemove = canRemove;
            return projectedChanged
                       ? ShellSnapshotProjectionUpdateResult::UpdatedInPlace
                       : ShellSnapshotProjectionUpdateResult::NoVisibleChange;
        }

        return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
    }

    return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
}

ShellSnapshotProjectionUpdateResult ShellSnapshotState::UpdateLibraryQueueItemSummary(
    int64_t const queueJobId,
    std::wstring_view const summary,
    std::wstring_view const searchQuery)
{
    auto const searchActive = !NormalizeShellSearchText(searchQuery).empty();
    for (auto& snapshot : m_latestSnapshot.libraryQueue)
    {
        if (snapshot.queueJobId != queueJobId)
        {
            continue;
        }

        auto const matchedBefore = !searchActive || MatchesLibraryQueueSearch(snapshot, searchQuery);
        auto const changed = snapshot.summary != summary;
        if (snapshot.summary != summary)
        {
            snapshot.summary = summary;
            ++m_version;
        }

        auto const matchedAfter = !searchActive || MatchesLibraryQueueSearch(snapshot, searchQuery);
        if (searchActive && matchedBefore != matchedAfter)
        {
            return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
        }

        if (searchActive && !matchedAfter)
        {
            return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
        }

        for (auto& projectedSnapshot : m_projectedSnapshot.libraryQueue)
        {
            if (projectedSnapshot.queueJobId != queueJobId)
            {
                continue;
            }

            auto const projectedChanged = projectedSnapshot.summary != summary;
            projectedSnapshot.summary = summary;
            return projectedChanged
                       ? ShellSnapshotProjectionUpdateResult::UpdatedInPlace
                       : ShellSnapshotProjectionUpdateResult::NoVisibleChange;
        }

        return changed
                   ? ShellSnapshotProjectionUpdateResult::RequiresRefresh
                   : ShellSnapshotProjectionUpdateResult::NoVisibleChange;
    }

    return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
}

ShellSnapshotProjectionUpdateResult ShellSnapshotState::UpdateProjectedLibraryTrack(
    LibraryTrackSnapshot const& snapshot,
    ShellViewProjectionOptions const& projectionOptions)
{
    auto const latestChanged = UpsertLibraryTrackSnapshotEntry(
        m_latestSnapshot.libraryTracks,
        snapshot);
    if (latestChanged)
    {
        ++m_version;
    }

    auto const projectedSnapshot = ApplyLibraryTrackProjectionPolicy(snapshot, projectionOptions);
    auto const searchActive = !NormalizeShellSearchText(projectionOptions.searchQuery).empty();
    auto const matchesProjectedSearch =
        !searchActive || MatchesProjectedLibraryTrackSearch(projectedSnapshot, projectionOptions.searchQuery);
    auto const projectedIt = std::find_if(
        m_projectedSnapshot.libraryTracks.begin(),
        m_projectedSnapshot.libraryTracks.end(),
        [&](LibraryTrackSnapshot const& candidate)
        {
            return candidate.trackId == projectedSnapshot.trackId;
        });

    if (searchActive &&
        (projectedIt != m_projectedSnapshot.libraryTracks.end()) != matchesProjectedSearch)
    {
        return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
    }

    if (!searchActive && projectedIt == m_projectedSnapshot.libraryTracks.end())
    {
        return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
    }

    if (projectedIt == m_projectedSnapshot.libraryTracks.end())
    {
        return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
    }

    auto const projectedChanged = !MatchesLibraryTrackSnapshot(*projectedIt, projectedSnapshot);
    *projectedIt = projectedSnapshot;
    return projectedChanged
               ? ShellSnapshotProjectionUpdateResult::UpdatedInPlace
               : ShellSnapshotProjectionUpdateResult::NoVisibleChange;
}

ShellSnapshotProjectionUpdateResult ShellSnapshotState::UpdateProjectedLibraryTracks(
    std::vector<LibraryTrackSnapshot> const& snapshots,
    ShellViewProjectionOptions const& projectionOptions)
{
    struct ProjectedTrackWrite
    {
        size_t index = 0;
        LibraryTrackSnapshot snapshot;
    };

    auto latestChanged = false;
    for (auto const& snapshot : snapshots)
    {
        latestChanged =
            UpsertLibraryTrackSnapshotEntry(m_latestSnapshot.libraryTracks, snapshot) ||
            latestChanged;
    }
    if (latestChanged)
    {
        ++m_version;
    }

    auto const searchActive = !NormalizeShellSearchText(projectionOptions.searchQuery).empty();
    std::vector<ProjectedTrackWrite> projectedWrites;
    projectedWrites.reserve(snapshots.size());
    for (auto const& snapshot : snapshots)
    {
        auto projectedSnapshot = ApplyLibraryTrackProjectionPolicy(snapshot, projectionOptions);
        auto const matchesProjectedSearch =
            !searchActive ||
            MatchesProjectedLibraryTrackSearch(projectedSnapshot, projectionOptions.searchQuery);
        auto const projectedIt = std::find_if(
            m_projectedSnapshot.libraryTracks.begin(),
            m_projectedSnapshot.libraryTracks.end(),
            [&](LibraryTrackSnapshot const& candidate)
            {
                return candidate.trackId == projectedSnapshot.trackId;
            });

        if (searchActive &&
            (projectedIt != m_projectedSnapshot.libraryTracks.end()) != matchesProjectedSearch)
        {
            return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
        }

        if (!searchActive && projectedIt == m_projectedSnapshot.libraryTracks.end())
        {
            return ShellSnapshotProjectionUpdateResult::RequiresRefresh;
        }

        if (projectedIt == m_projectedSnapshot.libraryTracks.end())
        {
            continue;
        }

        projectedWrites.push_back(ProjectedTrackWrite{
            .index = static_cast<size_t>(
                std::distance(m_projectedSnapshot.libraryTracks.begin(), projectedIt)),
            .snapshot = std::move(projectedSnapshot),
        });
    }

    if (projectedWrites.empty())
    {
        return ShellSnapshotProjectionUpdateResult::NoVisibleChange;
    }

    auto projectedChanged = false;
    for (auto& write : projectedWrites)
    {
        projectedChanged =
            !MatchesLibraryTrackSnapshot(
                m_projectedSnapshot.libraryTracks[write.index],
                write.snapshot) ||
            projectedChanged;
        m_projectedSnapshot.libraryTracks[write.index] = std::move(write.snapshot);
    }

    return projectedChanged
               ? ShellSnapshotProjectionUpdateResult::UpdatedInPlace
               : ShellSnapshotProjectionUpdateResult::NoVisibleChange;
}

size_t ShellSnapshotState::TotalProjectedLibraryTrackCount(bool const searchActive) const noexcept
{
    return searchActive
               ? m_projectedSnapshot.libraryTracks.size()
               : m_latestSnapshot.libraryTrackTotalCount;
}

size_t ShellSnapshotState::TotalProjectedHistoryJobCount(bool const searchActive) const noexcept
{
    return searchActive
               ? m_projectedSnapshot.historyJobs.size()
               : m_latestSnapshot.historyJobTotalCount;
}

std::vector<HistoryJobSnapshot> ShellSnapshotState::ConvertHistoryJobEntries(
    std::vector<GenerationJobHistoryEntry> const& historyEntries)
{
    std::vector<HistoryJobSnapshot> snapshots;
    snapshots.reserve(historyEntries.size());
    for (auto const& entry : historyEntries)
    {
        HistoryJobSnapshot snapshot;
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
} // namespace Stereo2Spatial
