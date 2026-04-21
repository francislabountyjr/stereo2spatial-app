#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Data/LibraryStateDatabase.h"

namespace Stereo2Spatial
{
struct ShellDataLoadOptions
{
    std::wstring searchQuery;
    bool autoDeleteSpatialArtifactEnabled = false;
    bool autoSkipBinauralArtifactEnabled = false;
    uint32_t initialLibraryTrackCount = 0;
    uint32_t initialHistoryJobCount = 0;
    bool loadModelInventory = true;
};

struct HistoryJobSnapshot
{
    int64_t jobId = 0;
    std::wstring title;
    std::wstring summary;
    std::wstring status;
    std::wstring pathText;
    std::wstring artifactSummary;
    std::wstring inferenceSummary;
};

struct ModelInventorySnapshot
{
    std::wstring title;
    std::wstring summary;
    std::wstring status;
    std::wstring pathText;
    std::wstring contractSummary;
};

struct ShellDataSnapshot
{
    std::wstring stateRootPath;
    std::wstring managedModelsPath;
    std::wstring outputsPath;
    std::wstring logsPath;
    std::wstring refreshSummary;
    std::wstring healthWarningSummary;
    size_t libraryTrackTotalCount = 0;
    size_t historyJobTotalCount = 0;
    size_t modelInventoryTotalCount = 0;
    bool libraryTracksFullyLoaded = true;
    bool historyJobsFullyLoaded = true;
    bool modelInventoryFullyLoaded = true;
    std::vector<LibraryRootSnapshot> libraryRoots;
    std::vector<LibraryTrackSnapshot> libraryTracks;
    std::vector<LibraryQueueSnapshot> libraryQueue;
    std::vector<HistoryJobSnapshot> historyJobs;
    std::vector<ModelInventorySnapshot> modelInventory;
};

struct InterruptedGenerationRecoverySummary
{
    size_t completedShellJobs = 0;
    size_t failedShellJobs = 0;
    size_t failedLibraryJobs = 0;
};

InterruptedGenerationRecoverySummary RecoverInterruptedGenerationState(std::wstring_view stateRootPath);
ShellDataSnapshot LoadShellDataSnapshot(
    std::wstring_view stateRootPath,
    std::wstring_view selectedModelPathHint = {},
    ShellDataLoadOptions const& loadOptions = {});
} // namespace Stereo2Spatial
