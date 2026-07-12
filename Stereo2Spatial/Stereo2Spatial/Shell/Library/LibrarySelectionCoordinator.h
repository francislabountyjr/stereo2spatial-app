#pragma once

#include "Backend/Model/SpatialDiTConfig.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

#include <optional>
#include <string>
#include <vector>

namespace Stereo2Spatial
{
struct ShellSelectedLibraryTrackDetails
{
    std::wstring title;
    std::wstring browseSummary;
    std::wstring summary;
    std::wstring pathText;
    std::wstring badgeText;
};

class ShellLibrarySelectionCoordinator
{
  public:
    [[nodiscard]] static std::wstring BuildSelectedTrackTitle(
        std::optional<ShellSelectedLibraryTrackDetails> const& details);
    [[nodiscard]] static std::wstring BuildSelectedTrackSummary(
        std::optional<ShellSelectedLibraryTrackDetails> const& details);
    [[nodiscard]] static std::wstring BuildSelectedTrackTechnicalSummary(
        std::optional<ShellSelectedLibraryTrackDetails> const& details);
    [[nodiscard]] static std::wstring BuildSelectedTrackPath(
        std::optional<ShellSelectedLibraryTrackDetails> const& details);
    [[nodiscard]] static std::wstring BuildSelectedTrackBadge(
        std::optional<ShellSelectedLibraryTrackDetails> const& details);
    [[nodiscard]] static std::wstring BuildSelectionSummary(
        std::vector<LibraryTrackSnapshot> const& libraryTracks,
        std::vector<int64_t> const& selectedTrackIds,
        bool autoDeleteSpatialArtifactEnabled,
        bool autoSkipBinauralArtifactEnabled,
        s2s::model::SpatialOutputMode outputMode =
            s2s::model::SpatialOutputMode::SpeakerLayout);
    [[nodiscard]] static bool CanQueueSelectedTracks(
        std::vector<LibraryTrackSnapshot> const& libraryTracks,
        std::vector<int64_t> const& selectedTrackIds,
        bool autoDeleteSpatialArtifactEnabled,
        bool autoSkipBinauralArtifactEnabled,
        s2s::model::SpatialOutputMode outputMode =
            s2s::model::SpatialOutputMode::SpeakerLayout);
    [[nodiscard]] static bool CanDeleteSelectedSpatialArtifacts(
        std::vector<LibraryTrackSnapshot> const& libraryTracks,
        std::vector<int64_t> const& selectedTrackIds);
    [[nodiscard]] static bool CanDeleteSelectedBinauralArtifacts(
        std::vector<LibraryTrackSnapshot> const& libraryTracks,
        std::vector<int64_t> const& selectedTrackIds);
};
} // namespace Stereo2Spatial
