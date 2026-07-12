#pragma once

#include "Backend/Model/SpatialDiTConfig.h"
#include "Data/LibraryStateDatabase.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
enum class ShellLibraryQueueMutationAction
{
    Prioritize,
    Cancel,
    Retry,
    Remove,
};

struct ShellLibraryGenerationQueueRequest
{
    std::wstring modelTitle;
    std::wstring modelPath;
    std::wstring modelProvenanceKind;
    std::wstring modelProvenanceValue;
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring generationSolverId;
    int64_t generationSolverSteps = 64;
    std::wstring generationSamplingOrderId{L"timestep_major"};
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
    int64_t generationSeed = s2s::model::kDefaultInferenceSeed;
};

struct ShellLibraryGenerationQueueWorkItem
{
    int64_t trackId = 0;
    std::wstring title;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
};

struct ShellLibraryGenerationQueuePlan
{
    std::vector<ShellLibraryGenerationQueueWorkItem> workItems;
    int skippedCount = 0;
    std::wstring failureSummary;
};

struct ShellLibraryGenerationQueueExecutionResult
{
    std::vector<LibraryTrackSnapshot> refreshedTracks;
    std::vector<LibraryQueueSnapshot> refreshedQueue;
};

ShellLibraryGenerationQueuePlan BuildSingleLibraryTrackQueuePlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    int64_t trackId,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout);
ShellLibraryGenerationQueuePlan BuildBulkLibraryTrackQueuePlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    bool allowRegenerationWhenReady,
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout);
ShellLibraryGenerationQueueExecutionResult EnqueueLibraryGenerationPlan(
    std::wstring_view stateRootPath,
    ShellLibraryGenerationQueueRequest const& request,
    ShellLibraryGenerationQueuePlan const& plan);
std::wstring BuildLibraryGenerationQueueSummary(
    ShellLibraryGenerationQueuePlan const& plan,
    bool bulk);

struct ShellLibraryArtifactDeletionPlan
{
    std::vector<int64_t> targetTrackIds;
    int skippedCount = 0;
    std::wstring failureSummary;
};

struct ShellLibraryArtifactDeletionResult
{
    int deletedCount = 0;
    std::vector<LibraryTrackSnapshot> refreshedTracks;
};

ShellLibraryArtifactDeletionPlan BuildDeleteLibraryArtifactsPlan(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool deleteSpatialArtifacts,
    bool deleteBinauralArtifacts);
ShellLibraryArtifactDeletionResult DeleteLibraryArtifacts(
    std::wstring_view stateRootPath,
    ShellLibraryArtifactDeletionPlan const& plan,
    bool deleteSpatialArtifacts,
    bool deleteBinauralArtifacts);
std::wstring BuildDeleteLibraryArtifactsSummary(
    ShellLibraryArtifactDeletionPlan const& plan,
    int deletedCount,
    bool deleteSpatialArtifacts,
    bool deleteBinauralArtifacts);

struct ShellLibraryQueueMutationResult
{
    std::optional<LibraryTrackSnapshot> refreshedTrack;
    std::vector<LibraryQueueSnapshot> refreshedQueue;
    std::wstring successSummary;
    bool shouldPumpQueue = false;
};

ShellLibraryQueueMutationResult ModifyLibraryQueueJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    ShellLibraryQueueMutationAction action);
} // namespace Stereo2Spatial
