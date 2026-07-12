#pragma once

#include "Backend/Model/SpatialDiTConfig.h"
#include "Data/LibraryStateDatabase.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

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
    bool hasCapabilities = false;
    s2s::model::SpatialModelArchitecture architecture =
        s2s::model::SpatialModelArchitecture::Waveform;
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout;
    bool requiresVae = false;
    int targetChannels = 0;
    int mixStyleDim = 0;
    int sampleRate = 0;
    std::wstring channelLayout;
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
