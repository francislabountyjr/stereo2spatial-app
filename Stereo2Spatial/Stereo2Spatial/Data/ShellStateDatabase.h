#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Backend/Model/InferenceDefaults.h"

namespace Stereo2Spatial
{
struct PreparedGenerationJob
{
    std::wstring sessionName;
    std::wstring inputTitle;
    std::wstring inputPath;
    std::wstring modelTitle;
    std::wstring modelPath;
    std::wstring modelProvenanceKind;
    std::wstring modelProvenanceValue;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring outputRoot;
    std::wstring preferredDevice = L"auto";
    std::wstring inferenceSolver = L"auto";
    int64_t inferenceSolverSteps = 64;
    std::wstring samplingOrder = L"timestep_major";
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
    int64_t generationSeed = s2s::model::kDefaultInferenceSeed;
    int64_t queueJobId = 0;
    int64_t queueAttempt = 0;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
};

struct ActiveGenerationJobSnapshot
{
    int64_t jobId = 0;
    int64_t queueJobId = 0;
    int64_t queueAttempt = 0;
    std::wstring title;
    std::wstring status;
};

struct GenerationJobHistoryEntry
{
    int64_t jobId = 0;
    std::wstring title;
    std::wstring summary;
    std::wstring status;
    std::wstring pathText;
    std::wstring artifactSummary;
    std::wstring inferenceSummary;
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
};

struct GenerationJobExecutionUpdate
{
    std::wstring statusDetail;
    std::wstring spatialArtifactPath;
    std::wstring binauralArtifactPath;
    std::wstring warningSummary;
    int64_t inputSampleRate = 0;
    int64_t inputChannelCount = 0;
    int64_t inputFrameCount = 0;
    double inputDurationSeconds = 0.0;
    int64_t outputSampleRate = 0;
    int64_t outputChannelCount = 0;
    int64_t outputFrameCount = 0;
    double outputDurationSeconds = 0.0;
};

void EnsureShellStateDatabase(std::wstring_view stateRootPath);
int64_t InsertPreparedGenerationJob(
    std::wstring_view stateRootPath,
    PreparedGenerationJob const& job);
void MarkGenerationJobRunning(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail);
void UpdateGenerationJobProgress(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail);
void CompleteGenerationJobCompleted(
    std::wstring_view stateRootPath,
    int64_t jobId,
    GenerationJobExecutionUpdate const& update);
void FailGenerationJob(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view errorText);
int64_t StartQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    PreparedGenerationJob const& job,
    std::wstring_view statusDetail);
void UpdateQueuedGenerationJobExecutionProgress(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t historyJobId,
    std::wstring_view statusDetail);
void CompleteQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    GenerationJobExecutionUpdate const& update);
void FailQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view errorText);
void CancelQueuedGenerationJobExecution(
    std::wstring_view stateRootPath,
    int64_t queueJobId,
    int64_t trackId,
    int64_t historyJobId,
    std::wstring_view statusDetail);
std::vector<ActiveGenerationJobSnapshot> LoadActiveGenerationJobs(std::wstring_view stateRootPath);
size_t CountGenerationJobHistory(std::wstring_view stateRootPath);
size_t CountGenerationJobHistoryMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery);
std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistory(std::wstring_view stateRootPath);
std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryMatching(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery);
std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryPage(
    std::wstring_view stateRootPath,
    uint32_t offset,
    uint32_t limit);
std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryMatchingPage(
    std::wstring_view stateRootPath,
    std::wstring_view searchQuery,
    uint32_t offset,
    uint32_t limit);
bool DeleteGenerationJobHistoryEntry(
    std::wstring_view stateRootPath,
    int64_t jobId);
size_t ClearGenerationJobHistory(std::wstring_view stateRootPath);
} // namespace Stereo2Spatial
