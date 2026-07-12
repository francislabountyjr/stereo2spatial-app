#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "GenerationHistoryDatabase.h"

namespace Stereo2Spatial
{
using LibraryScanCancellationCallback = std::function<bool()>;

struct LibraryRootSnapshot
{
    std::wstring title;
    std::wstring summary;
    std::wstring pathText;
};

struct LibraryRootRemovalResult
{
    std::wstring removedRootPath;
    std::wstring displayName;
    size_t removedTrackCount = 0;
    size_t removedQueueJobCount = 0;
};

struct LibraryScanFailureSnapshot
{
    std::wstring rootPath;
    std::wstring sourcePath;
    std::wstring errorText;
    int64_t updatedAtMs = 0;
};

struct LibraryTrackSnapshot
{
    int64_t trackId = 0;
    std::wstring title;
    std::wstring browseSummary;
    std::wstring summary;
    std::wstring status;
    std::wstring badgeText;
    std::wstring pathText;
    std::wstring spatialPath;
    std::wstring binauralPath;
    std::wstring artist;
    std::wstring albumTitle;
    std::wstring queueActionLabel;
    bool hasSpatial = false;
    bool hasBinaural = false;
    bool canQueueGeneration = false;
};

struct LibraryQueueSnapshot
{
    int64_t queueJobId = 0;
    std::wstring title;
    std::wstring summary;
    std::wstring status;
    std::wstring pathText;
    bool canPrioritize = false;
    bool canCancel = false;
    bool canRetry = false;
    bool canRemove = false;
};

struct QueuedLibraryGenerationJob
{
    int64_t queueJobId = 0;
    int64_t trackId = 0;
    int64_t queueAttempt = 1;
    int64_t historyJobId = 0;
    std::wstring title;
    std::wstring sourcePath;
    std::wstring modelTitle;
    std::wstring modelPath;
    std::wstring modelProvenanceKind;
    std::wstring modelProvenanceValue;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring outputRoot;
    std::wstring inferenceSolver;
    int64_t inferenceSolverSteps = 64;
    std::wstring samplingOrder{L"timestep_major"};
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
    int64_t generationSeed = s2s::model::kDefaultInferenceSeed;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
};

struct LibraryGenerationJobSnapshot
{
    int64_t queueJobId = 0;
    int64_t trackId = 0;
    int64_t queueAttempt = 1;
    int64_t historyJobId = 0;
    std::wstring title;
    std::wstring sourcePath;
    std::wstring modelTitle;
    std::wstring modelPath;
    std::wstring modelProvenanceKind;
    std::wstring modelProvenanceValue;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring outputRoot;
    std::wstring status;
    std::wstring statusDetail;
    std::wstring errorText;
    std::wstring spatialArtifactPath;
    std::wstring binauralArtifactPath;
    bool cancelRequested = false;
};

struct LibraryGenerationQueueItemRequest
{
    int64_t trackId = 0;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
};

struct LibraryGenerationQueueBatchRequest
{
    std::wstring modelTitle;
    std::wstring modelPath;
    std::wstring modelProvenanceKind;
    std::wstring modelProvenanceValue;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring inferenceSolver;
    int64_t inferenceSolverSteps = 64;
    std::wstring samplingOrder{L"timestep_major"};
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
    int64_t generationSeed = s2s::model::kDefaultInferenceSeed;
    std::vector<LibraryGenerationQueueItemRequest> items;
};

void EnsureLibraryStateDatabase(std::wstring_view stateRootPath);
void AddLibraryRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath,
    LibraryScanCancellationCallback const& cancellationCallback = {});
LibraryRootRemovalResult RemoveLibraryRoot(std::wstring_view stateRootPath, std::wstring_view rootPath);
void RescanLibraryRoots(
    std::wstring_view stateRootPath,
    LibraryScanCancellationCallback const& cancellationCallback = {});
std::vector<LibraryRootSnapshot> LoadLibraryRoots(std::wstring_view stateRootPath);
size_t CountLibraryScanFailures(std::wstring_view stateRootPath);
size_t CountLibraryScanFailuresForRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath);
std::vector<LibraryScanFailureSnapshot> LoadLibraryScanFailures(std::wstring_view stateRootPath);
size_t CountLibraryTracks(std::wstring_view stateRootPath);
std::vector<LibraryTrackSnapshot> LoadLibraryTracks(std::wstring_view stateRootPath);
size_t CountLibraryTracksMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled);
std::vector<LibraryTrackSnapshot> LoadLibraryTracksMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled);
std::vector<LibraryTrackSnapshot> LoadLibraryTracksPage(
    std::wstring_view stateRootPath,
    uint32_t offset,
    uint32_t limit);
std::vector<LibraryTrackSnapshot> LoadLibraryTracksMatchingPage(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    uint32_t offset,
    uint32_t limit);
void RefreshLibraryTrackSearchEntry(
    std::wstring_view stateRootPath,
    int64_t trackId);
std::optional<LibraryTrackSnapshot> LoadLibraryTrack(std::wstring_view stateRootPath, int64_t trackId);
std::vector<LibraryQueueSnapshot> LoadLibraryGenerationQueue(std::wstring_view stateRootPath);
std::optional<int64_t> LoadLibraryTrackIdForQueueJob(std::wstring_view stateRootPath, int64_t queueJobId);
void EnqueueLibraryTrackGeneration(
    std::wstring_view stateRootPath,
    int64_t trackId,
    std::wstring_view modelTitle,
    std::wstring_view modelPath,
    std::wstring_view hrtfTitle,
    std::wstring_view hrtfPath,
    std::wstring_view inferenceSolver,
    int64_t inferenceSolverSteps,
    int64_t generationSeed,
    bool regenerateSpatialArtifact,
    bool writeBinauralArtifact,
    bool deleteSpatialArtifactAfterBinaural,
    std::wstring_view modelProvenanceKind = {},
    std::wstring_view modelProvenanceValue = {},
    std::wstring_view samplingOrder = L"timestep_major",
    std::optional<std::vector<float>> mixStyle = std::nullopt,
    std::wstring_view mixStyleLabel = {});
void EnqueueLibraryTrackGenerationBatch(
    std::wstring_view stateRootPath,
    LibraryGenerationQueueBatchRequest const& request);
void PrioritizeLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId);
void CancelLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId);
void RetryLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId);
void RemoveLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId);
void DeleteLibraryTrackArtifacts(
    std::wstring_view stateRootPath,
    int64_t trackId,
    bool deleteSpatialArtifact,
    bool deleteBinauralArtifact);
void BindLibraryGenerationJobHistory(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t queueAttempt,
    int64_t historyJobId);
std::optional<LibraryGenerationJobSnapshot> LoadLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId);
std::vector<LibraryGenerationJobSnapshot> LoadRunningLibraryGenerationJobs(std::wstring_view stateRootPath);
std::optional<QueuedLibraryGenerationJob> TakeNextQueuedLibraryGenerationJob(std::wstring_view stateRootPath);
bool IsLibraryGenerationJobCancellationRequested(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t queueAttempt);
void UpdateLibraryGenerationJobProgress(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    std::wstring_view statusDetail);
void CompleteLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    GenerationHistoryDatabase::ExecutionUpdate const& update);
void FailLibraryGenerationJob(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    std::wstring_view errorText);
} // namespace Stereo2Spatial
