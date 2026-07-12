#include "Shell/Library/LibrarySelectionCoordinator.h"

#include "Data/LibraryStateDatabase.h"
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
std::wstring ShellLibrarySelectionCoordinator::BuildSelectedTrackTitle(
    std::optional<ShellSelectedLibraryTrackDetails> const& details)
{
    return details ? details->title : std::wstring{L"No library track selected"};
}

std::wstring ShellLibrarySelectionCoordinator::BuildSelectedTrackSummary(
    std::optional<ShellSelectedLibraryTrackDetails> const& details)
{
    if (!details)
    {
        return L"Select a track to see playback details.";
    }

    if (!details->browseSummary.empty())
    {
        return details->browseSummary;
    }

    return details->summary;
}

std::wstring ShellLibrarySelectionCoordinator::BuildSelectedTrackTechnicalSummary(
    std::optional<ShellSelectedLibraryTrackDetails> const& details)
{
    if (!details || details->browseSummary.empty())
    {
        return {};
    }

    return details->summary;
}

std::wstring ShellLibrarySelectionCoordinator::BuildSelectedTrackPath(
    std::optional<ShellSelectedLibraryTrackDetails> const& details)
{
    return details ? details->pathText : std::wstring{};
}

std::wstring ShellLibrarySelectionCoordinator::BuildSelectedTrackBadge(
    std::optional<ShellSelectedLibraryTrackDetails> const& details)
{
    return details ? details->badgeText : std::wstring{L"No track selected"};
}

std::wstring ShellLibrarySelectionCoordinator::BuildSelectionSummary(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    s2s::model::SpatialOutputMode const outputMode)
{
    if (selectedTrackIds.empty())
    {
        return L"No tracks selected.";
    }

    int selectedCount = 0;
    int queueableCount = 0;
    int deletableSpatialCount = 0;
    int deletableBinauralCount = 0;
    for (auto const& track : libraryTracks)
    {
        if (!ContainsTrackId(selectedTrackIds, track.trackId))
        {
            continue;
        }

        ++selectedCount;
        auto const decision = ::Stereo2Spatial::EvaluateLibraryQueuePolicy(
            track.hasSpatial,
            track.hasBinaural,
            track.canQueueGeneration,
            autoDeleteSpatialArtifactEnabled,
            autoSkipBinauralArtifactEnabled,
            false,
            outputMode);
        if (decision.shouldQueue)
        {
            ++queueableCount;
        }
        if (track.hasSpatial)
        {
            ++deletableSpatialCount;
        }
        if (track.hasBinaural)
        {
            ++deletableBinauralCount;
        }
    }

    if (selectedCount == 0)
    {
        return L"No tracks selected.";
    }

    if (outputMode == s2s::model::SpatialOutputMode::DirectBinaural)
    {
        return std::to_wstring(selectedCount) + L" selected | " +
               std::to_wstring(queueableCount) + L" need direct binaural | " +
               std::to_wstring(deletableBinauralCount) + L" have binaural";
    }

    return std::to_wstring(selectedCount) + L" selected | " +
           std::to_wstring(queueableCount) + L" need work | " +
           std::to_wstring(deletableSpatialCount) + L" have 7.1.4 | " +
           std::to_wstring(deletableBinauralCount) + L" have binaural";
}

bool ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds,
    bool autoDeleteSpatialArtifactEnabled,
    bool autoSkipBinauralArtifactEnabled,
    s2s::model::SpatialOutputMode const outputMode)
{
    for (auto const& track : libraryTracks)
    {
        if (!ContainsTrackId(selectedTrackIds, track.trackId))
        {
            continue;
        }

        auto const decision = ::Stereo2Spatial::EvaluateLibraryQueuePolicy(
            track.hasSpatial,
            track.hasBinaural,
            track.canQueueGeneration,
            autoDeleteSpatialArtifactEnabled,
            autoSkipBinauralArtifactEnabled,
            false,
            outputMode);
        if (decision.shouldQueue)
        {
            return true;
        }
    }

    return false;
}

bool ShellLibrarySelectionCoordinator::CanDeleteSelectedSpatialArtifacts(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds)
{
    return std::any_of(
        libraryTracks.begin(),
        libraryTracks.end(),
        [&selectedTrackIds](LibraryTrackSnapshot const& track)
        {
            return track.hasSpatial && ContainsTrackId(selectedTrackIds, track.trackId);
        });
}

bool ShellLibrarySelectionCoordinator::CanDeleteSelectedBinauralArtifacts(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    std::vector<int64_t> const& selectedTrackIds)
{
    return std::any_of(
        libraryTracks.begin(),
        libraryTracks.end(),
        [&selectedTrackIds](LibraryTrackSnapshot const& track)
        {
            return track.hasBinaural && ContainsTrackId(selectedTrackIds, track.trackId);
        });
}
} // namespace Stereo2Spatial
