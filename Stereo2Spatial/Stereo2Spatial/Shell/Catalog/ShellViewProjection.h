#pragma once

#include "Backend/Model/SpatialDiTConfig.h"

#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

namespace Stereo2Spatial
{
struct ShellViewProjectionOptions
{
    std::wstring searchQuery;
    bool autoDeleteSpatialArtifactEnabled = false;
    bool autoSkipBinauralArtifactEnabled = false;
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout;
};

struct ShellViewProjectedSnapshot
{
    std::vector<LibraryRootSnapshot> libraryRoots;
    std::vector<LibraryTrackSnapshot> libraryTracks;
    std::vector<LibraryQueueSnapshot> libraryQueue;
    std::vector<HistoryJobSnapshot> historyJobs;
    std::vector<ModelInventorySnapshot> modelInventory;
};

struct LibraryQueuePolicyDecision
{
    bool readyForPolicy = false;
    bool shouldQueue = false;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
    std::wstring actionLabel;
};

std::wstring NormalizeShellSearchText(std::wstring_view value);
std::wstring BuildShellSearchIndex(std::initializer_list<std::wstring_view> fields);
bool ContainsShellSearchText(std::wstring_view haystack, std::wstring_view needle);
bool MatchesShellSearchIndex(std::wstring_view searchIndex, std::wstring_view normalizedNeedle);

LibraryQueuePolicyDecision EvaluateLibraryQueuePolicy(
    bool hasSpatial,
    bool hasBinaural,
    bool canQueueGeneration,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    bool allowRegenerationWhenReady,
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout);

LibraryTrackSnapshot ApplyLibraryTrackProjectionPolicy(
    LibraryTrackSnapshot snapshot,
    ShellViewProjectionOptions const& options);

std::vector<LibraryRootSnapshot> BuildProjectedLibraryRoots(
    std::vector<LibraryRootSnapshot> const& libraryRoots,
    std::wstring_view searchQuery);
std::vector<LibraryTrackSnapshot> BuildProjectedLibraryTracks(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    ShellViewProjectionOptions const& options);
std::vector<LibraryQueueSnapshot> BuildProjectedLibraryQueue(
    std::vector<LibraryQueueSnapshot> const& libraryQueue,
    std::wstring_view searchQuery);
std::vector<HistoryJobSnapshot> BuildProjectedHistoryJobs(
    std::vector<HistoryJobSnapshot> const& historyJobs,
    std::wstring_view searchQuery);
std::vector<ModelInventorySnapshot> BuildProjectedModelInventory(
    std::vector<ModelInventorySnapshot> const& modelInventory,
    std::wstring_view searchQuery);

ShellViewProjectedSnapshot BuildShellViewProjection(
    ShellDataSnapshot const& snapshot,
    ShellViewProjectionOptions const& options);
} // namespace Stereo2Spatial
