#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Data/LibraryStateDatabase.h"
#include "Shell/Generation/GenerationJobRunner.h"

namespace Stereo2Spatial
{
struct ShellHistoryRefreshState
{
    size_t totalCount = 0;
    bool fullyLoaded = true;
    std::vector<GenerationHistoryDatabase::HistoryEntry> entries;
};

uint32_t HistoryRefreshEntryCount(size_t totalCount, uint32_t visibleCount) noexcept;
ShellHistoryRefreshState LoadHistoryJobsForShellView(
    std::wstring_view stateRootPath,
    uint32_t visibleCount);

using PreparedGenerationExecutor = std::function<GenerationHistoryDatabase::ExecutionUpdate(
    GenerationHistoryDatabase::PreparedJob const&,
    GenerationJobProgressCallback const&,
    GenerationJobCancellationCallback const&)>;

struct QueuedLibraryGenerationExecutionResult
{
    bool completed = false;
    bool failed = false;
    bool cancelled = false;
    bool stopQueueProcessing = false;
    bool refreshedCollections = false;
    std::wstring terminalSummary;
    std::optional<LibraryTrackSnapshot> refreshedTrack;
    std::vector<LibraryQueueSnapshot> refreshedQueue;
    ShellHistoryRefreshState refreshedHistoryState;
};

QueuedLibraryGenerationExecutionResult ExecuteQueuedLibraryGenerationJob(
    std::wstring_view stateRootPath,
    QueuedLibraryGenerationJob const& queuedJob,
    std::string_view preferredDevice,
    uint32_t visibleHistoryJobCount,
    GenerationJobProgressCallback const& progressCallback = {},
    PreparedGenerationExecutor const& preparedGenerationExecutor = {});
} // namespace Stereo2Spatial
