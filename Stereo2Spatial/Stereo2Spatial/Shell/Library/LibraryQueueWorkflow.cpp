#include "Shell/Library/LibraryQueueWorkflow.h"

#include "Shell/Catalog/ShellViewProjection.h"

#include <algorithm>

namespace
{
bool ContainsTrackId(std::vector<int64_t> const& selectedTrackIds, int64_t trackId)
{
    return std::find(selectedTrackIds.begin(), selectedTrackIds.end(), trackId) != selectedTrackIds.end();
}
} // namespace

namespace Stereo2Spatial
{
ShellLibraryGenerationQueuePlan BuildSingleLibraryTrackQueuePlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    int64_t const trackId,
    bool const autoDeleteSpatialArtifactEnabled,
    bool const autoSkipBinauralArtifactEnabled,
    s2s::model::SpatialOutputMode const outputMode)
{
    ShellLibraryGenerationQueuePlan plan;
    auto const selectedTrack = std::find_if(
        libraryTracks.begin(),
        libraryTracks.end(),
        [trackId](LibraryTrackSnapshot const& track)
        {
            return track.trackId == trackId;
        });
    if (selectedTrack == libraryTracks.end())
    {
        plan.failureSummary = L"The selected library track is no longer available in the indexed library.";
        return plan;
    }

    auto const decision = EvaluateLibraryQueuePolicy(
        selectedTrack->hasSpatial,
        selectedTrack->hasBinaural,
        selectedTrack->canQueueGeneration,
        autoDeleteSpatialArtifactEnabled,
        autoSkipBinauralArtifactEnabled,
        true,
        outputMode);
    if (!decision.shouldQueue)
    {
        plan.failureSummary = L"The selected track already satisfies the current output policy.";
        return plan;
    }

    plan.workItems.push_back(ShellLibraryGenerationQueueWorkItem{
        .trackId = selectedTrack->trackId,
        .title = selectedTrack->title,
        .regenerateSpatialArtifact = decision.regenerateSpatialArtifact,
        .writeBinauralArtifact = decision.writeBinauralArtifact,
        .deleteSpatialArtifactAfterBinaural = decision.deleteSpatialArtifactAfterBinaural,
    });
    return plan;
}

ShellLibraryGenerationQueuePlan BuildBulkLibraryTrackQueuePlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool const autoDeleteSpatialArtifactEnabled,
    bool const autoSkipBinauralArtifactEnabled,
    bool const allowRegenerationWhenReady,
    s2s::model::SpatialOutputMode const outputMode)
{
    ShellLibraryGenerationQueuePlan plan;
    if (selectedTrackIds.empty())
    {
        plan.failureSummary = L"Select one or more library tracks before queueing bulk generation.";
        return plan;
    }

    for (auto const& track : libraryTracks)
    {
        if (!ContainsTrackId(selectedTrackIds, track.trackId))
        {
            continue;
        }

        auto const decision = EvaluateLibraryQueuePolicy(
            track.hasSpatial,
            track.hasBinaural,
            track.canQueueGeneration,
            autoDeleteSpatialArtifactEnabled,
            autoSkipBinauralArtifactEnabled,
            allowRegenerationWhenReady,
            outputMode);
        if (!decision.shouldQueue)
        {
            ++plan.skippedCount;
            continue;
        }

        plan.workItems.push_back(ShellLibraryGenerationQueueWorkItem{
            .trackId = track.trackId,
            .title = track.title,
            .regenerateSpatialArtifact = decision.regenerateSpatialArtifact,
            .writeBinauralArtifact = decision.writeBinauralArtifact,
            .deleteSpatialArtifactAfterBinaural = decision.deleteSpatialArtifactAfterBinaural,
        });
    }

    if (plan.workItems.empty())
    {
        plan.failureSummary = L"The selected tracks already satisfy the current output policy.";
    }

    return plan;
}

ShellLibraryGenerationQueueExecutionResult EnqueueLibraryGenerationPlan(
    std::wstring_view const stateRootPath,
    ShellLibraryGenerationQueueRequest const& request,
    ShellLibraryGenerationQueuePlan const& plan)
{
    ShellLibraryGenerationQueueExecutionResult result;
    result.refreshedTracks.reserve(plan.workItems.size());

    LibraryGenerationQueueBatchRequest batchRequest;
    batchRequest.modelTitle = request.modelTitle;
    batchRequest.modelPath = request.modelPath;
    batchRequest.modelProvenanceKind = request.modelProvenanceKind;
    batchRequest.modelProvenanceValue = request.modelProvenanceValue;
    batchRequest.hrtfTitle = request.hrtfTitle;
    batchRequest.hrtfPath = request.hrtfPath;
    batchRequest.inferenceSolver = request.generationSolverId;
    batchRequest.inferenceSolverSteps = request.generationSolverSteps;
    batchRequest.samplingOrder = request.generationSamplingOrderId;
    batchRequest.mixStyle = request.mixStyle;
    batchRequest.mixStyleLabel = request.mixStyleLabel;
    batchRequest.generationSeed = request.generationSeed;
    batchRequest.items.reserve(plan.workItems.size());
    for (auto const& workItem : plan.workItems)
    {
        batchRequest.items.push_back(LibraryGenerationQueueItemRequest{
            .trackId = workItem.trackId,
            .regenerateSpatialArtifact = workItem.regenerateSpatialArtifact,
            .writeBinauralArtifact = workItem.writeBinauralArtifact,
            .deleteSpatialArtifactAfterBinaural = workItem.deleteSpatialArtifactAfterBinaural,
        });
    }

    EnqueueLibraryTrackGenerationBatch(
        stateRootPath,
        batchRequest);

    for (auto const& workItem : plan.workItems)
    {
        if (auto const trackSnapshot = LoadLibraryTrack(stateRootPath, workItem.trackId))
        {
            result.refreshedTracks.push_back(*trackSnapshot);
        }
    }

    result.refreshedQueue = LoadLibraryGenerationQueue(stateRootPath);
    return result;
}

std::wstring BuildLibraryGenerationQueueSummary(
    ShellLibraryGenerationQueuePlan const& plan,
    bool const bulk)
{
    if (!bulk)
    {
        return L"Queued the selected library track for generation.";
    }

    auto summary = L"Queued " + std::to_wstring(plan.workItems.size()) + L" selected track(s) for generation.";
    if (plan.skippedCount > 0)
    {
        summary += L" Skipped " + std::to_wstring(plan.skippedCount) + L" track(s) that already match the current output policy.";
    }

    return summary;
}

ShellLibraryArtifactDeletionPlan BuildDeleteLibraryArtifactsPlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool const deleteSpatialArtifacts,
    bool const deleteBinauralArtifacts)
{
    ShellLibraryArtifactDeletionPlan plan;
    if (selectedTrackIds.empty())
    {
        plan.failureSummary = L"Select one or more library tracks before deleting generated files.";
        return plan;
    }

    for (auto const& track : libraryTracks)
    {
        if (!ContainsTrackId(selectedTrackIds, track.trackId))
        {
            continue;
        }

        auto const hasTargetArtifact =
            (deleteSpatialArtifacts && track.hasSpatial) ||
            (deleteBinauralArtifacts && track.hasBinaural);
        if (!hasTargetArtifact)
        {
            ++plan.skippedCount;
            continue;
        }

        plan.targetTrackIds.push_back(track.trackId);
    }

    if (plan.targetTrackIds.empty())
    {
        plan.failureSummary = L"None of the selected tracks currently contain the requested generated files.";
    }

    return plan;
}

ShellLibraryArtifactDeletionResult DeleteLibraryArtifacts(
    std::wstring_view const stateRootPath,
    ShellLibraryArtifactDeletionPlan const& plan,
    bool const deleteSpatialArtifacts,
    bool const deleteBinauralArtifacts)
{
    ShellLibraryArtifactDeletionResult result;
    result.refreshedTracks.reserve(plan.targetTrackIds.size());

    for (auto const trackId : plan.targetTrackIds)
    {
        DeleteLibraryTrackArtifacts(
            stateRootPath,
            trackId,
            deleteSpatialArtifacts,
            deleteBinauralArtifacts);
        ++result.deletedCount;
        if (auto const trackSnapshot = LoadLibraryTrack(stateRootPath, trackId))
        {
            result.refreshedTracks.push_back(*trackSnapshot);
        }
    }

    return result;
}

std::wstring BuildDeleteLibraryArtifactsSummary(
    ShellLibraryArtifactDeletionPlan const& plan,
    int const deletedCount,
    bool const deleteSpatialArtifacts,
    bool const deleteBinauralArtifacts)
{
    auto operationLabel = std::wstring{};
    if (deleteSpatialArtifacts && deleteBinauralArtifacts)
    {
        operationLabel = L"7.1.4 and binaural files";
    }
    else if (deleteSpatialArtifacts)
    {
        operationLabel = L"7.1.4 files";
    }
    else
    {
        operationLabel = L"binaural files";
    }

    auto summary = L"Deleted " + std::to_wstring(deletedCount) + L" " + operationLabel + L" from the selected track(s).";
    if (plan.skippedCount > 0)
    {
        summary += L" Skipped " + std::to_wstring(plan.skippedCount) + L" track(s) that did not have those files.";
    }

    return summary;
}

ShellLibraryQueueMutationResult ModifyLibraryQueueJob(
    std::wstring_view const stateRootPath,
    int64_t const queueJobId,
    ShellLibraryQueueMutationAction const action)
{
    ShellLibraryQueueMutationResult result;
    auto const affectedTrackId = LoadLibraryTrackIdForQueueJob(stateRootPath, queueJobId);

    switch (action)
    {
    case ShellLibraryQueueMutationAction::Prioritize:
        PrioritizeLibraryGenerationJob(stateRootPath, queueJobId);
        result.successSummary = L"Moved the selected job to the front of the queue.";
        result.shouldPumpQueue = true;
        break;
    case ShellLibraryQueueMutationAction::Cancel:
        CancelLibraryGenerationJob(stateRootPath, queueJobId);
        if (auto const queueSnapshot = LoadLibraryGenerationJob(stateRootPath, queueJobId);
            queueSnapshot.has_value() && queueSnapshot->status == L"running" && queueSnapshot->cancelRequested)
        {
            result.successSummary = L"Cancellation requested for the selected running job.";
        }
        else
        {
            result.successSummary = L"Cancelled the selected queued job.";
        }
        break;
    case ShellLibraryQueueMutationAction::Retry:
        RetryLibraryGenerationJob(stateRootPath, queueJobId);
        result.successSummary = L"Requeued the selected job.";
        result.shouldPumpQueue = true;
        break;
    case ShellLibraryQueueMutationAction::Remove:
        RemoveLibraryGenerationJob(stateRootPath, queueJobId);
        result.successSummary = L"Removed the selected finished queue item.";
        break;
    }

    if (affectedTrackId.has_value())
    {
        result.refreshedTrack = LoadLibraryTrack(stateRootPath, *affectedTrackId);
    }
    result.refreshedQueue = LoadLibraryGenerationQueue(stateRootPath);
    return result;
}
} // namespace Stereo2Spatial
