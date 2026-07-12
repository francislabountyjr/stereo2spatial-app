#pragma once

#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"
#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Library/LibraryQueueWorker.h"
#include "Shell/Library/LibraryQueueWorkflow.h"

#include <cstddef>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellLibraryQueueOperationState
{
    bool workerInFlight = false;
};

struct ShellLibraryQueueOperationAccess
{
    std::function<bool()> workerInFlight;
    std::function<void(bool value)> setWorkerInFlight;
};

inline ShellLibraryQueueOperationAccess BindShellLibraryQueueOperationState(
    ShellLibraryQueueOperationState& state)
{
    return ShellLibraryQueueOperationAccess{
        .workerInFlight =
            [&state]()
        {
            return state.workerInFlight;
        },
        .setWorkerInFlight =
            [&state](bool const value)
        {
            state.workerInFlight = value;
        },
    };
}

struct ShellLibraryQueueCommandContext
{
    std::wstring stateRootPath;
    std::wstring selectedHrtfPath;
    std::function<std::optional<ShellSelectedModelDetails>()> selectedModelDetails;
    std::function<std::vector<LibraryTrackSnapshot>()> projectedLibraryTracks;
    std::function<std::vector<int64_t>()> selectedLibraryTrackIds;
    std::function<bool()> autoDeleteSpatialArtifactEnabled;
    std::function<bool()> autoSkipBinauralArtifactEnabled;
    std::function<std::wstring()> generationSolverId;
    std::function<int64_t()> generationSolverSteps;
    std::function<std::wstring()> generationSamplingOrderId;
    std::function<std::optional<std::vector<float>>()> generationMixStyleValues;
    std::function<std::wstring()> generationMixStyleLabel;
    std::function<int64_t()> generationSeed;
    std::function<bool()> preferGpuEnabled;
    std::function<bool()> historySearchActive;
    std::function<uint32_t()> visibleHistoryJobCount;
    std::function<bool()> queueWorkerAutomationDisabled;
    std::function<void(int64_t queueJobId)> startedQueueJob;
    std::function<void(int64_t queueJobId, std::wstring_view statusDetail)> reportQueueJobProgress;
    std::function<void(int64_t queueJobId)> clearQueueJobProgress;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(LibraryTrackSnapshot const& snapshot)> upsertLatestLibraryTrackSnapshot;
    std::function<void(LibraryTrackSnapshot const& snapshot)> applyProjectedLibraryTrackUpdate;
    std::function<void(std::vector<LibraryTrackSnapshot> const& snapshots)> applyProjectedLibraryTrackUpdates;
    std::function<void(std::vector<LibraryQueueSnapshot> queueSnapshots)> replaceLatestLibraryQueue;
    std::function<void()> refreshProjectedLibraryQueueView;
    std::function<void(
        std::vector<HistoryJobSnapshot> historySnapshots,
        size_t totalCount,
        bool fullyLoaded)>
        replaceLatestHistoryJobs;
    std::function<void()> refreshProjectedHistoryJobsView;
    std::function<std::vector<HistoryJobSnapshot>(
        std::vector<GenerationJobHistoryEntry> const& historyEntries)>
        convertHistoryJobEntries;
    std::function<void()> refreshNativeModelResidencyState;
    std::function<void()> pumpLibraryGenerationQueue;
    std::function<void(winrt::hstring const& summary)> queueRefresh;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
    std::function<ShellLibraryGenerationQueueExecutionResult(
        std::wstring_view stateRootPath,
        ShellLibraryGenerationQueueRequest const& request,
        ShellLibraryGenerationQueuePlan const& plan)>
        enqueueLibraryGenerationPlan;
    std::function<ShellLibraryArtifactDeletionResult(
        std::wstring_view stateRootPath,
        ShellLibraryArtifactDeletionPlan const& plan,
        bool deleteSpatialArtifacts,
        bool deleteBinauralArtifacts)>
        deleteLibraryArtifacts;
    std::function<ShellLibraryQueueMutationResult(
        std::wstring_view stateRootPath,
        int64_t queueJobId,
        ShellLibraryQueueMutationAction action)>
        modifyLibraryQueueJob;
    std::function<ShellLibraryQueueWorkerStepResult(
        ShellLibraryQueueWorkerStepContext const& stepContext)>
        executeNextLibraryQueueWorkerStep;
    std::function<PreparedGenerationExecutor()> makePreparedGenerationExecutor;
    std::function<void(
        int processedCount,
        int completedCount,
        int failedCount)>
        executeQueueFinishedNotification;
};

winrt::Windows::Foundation::IAsyncAction ExecuteQueueLibraryTrackGenerationCommandAsync(
    ShellLibraryQueueCommandContext context,
    int64_t trackId);
winrt::Windows::Foundation::IAsyncAction ExecuteQueueSelectedLibraryTrackGenerationCommandAsync(
    ShellLibraryQueueCommandContext context,
    bool allowRegenerationWhenReady);
winrt::Windows::Foundation::IAsyncAction ExecuteDeleteSelectedLibraryArtifactsCommandAsync(
    ShellLibraryQueueCommandContext context,
    bool deleteSpatialArtifacts,
    bool deleteBinauralArtifacts);
winrt::Windows::Foundation::IAsyncAction ExecuteModifyLibraryQueueJobCommandAsync(
    ShellLibraryQueueCommandContext context,
    int64_t queueJobId,
    ShellLibraryQueueMutationAction action);
winrt::Windows::Foundation::IAsyncAction ExecutePumpLibraryGenerationQueueCommandAsync(
    ShellLibraryQueueCommandContext context,
    ShellLibraryQueueOperationAccess operationAccess);
} // namespace Stereo2Spatial
