#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct ShellSelectionRestorePlan
{
    bool hasPrimaryLibraryTrack = false;
    uint32_t primaryLibraryTrackIndex = 0;
    std::vector<uint32_t> selectedLibraryTrackIndices;
    std::vector<int64_t> selectedLibraryTrackIds;
    bool hasSelectedModel = false;
    uint32_t selectedModelIndex = 0;
};

template <typename TPathMatches>
ShellSelectionRestorePlan BuildShellSelectionRestorePlan(
    std::vector<int64_t> const& visibleLibraryTrackIds,
    std::vector<int64_t> const& requestedLibraryTrackIds,
    int64_t const requestedPrimaryLibraryTrackId,
    std::vector<std::wstring> const& visibleModelPaths,
    std::wstring_view const requestedModelPath,
    TPathMatches&& pathMatches)
{
    ShellSelectionRestorePlan plan;
    plan.selectedLibraryTrackIndices.reserve(
        std::min(visibleLibraryTrackIds.size(), requestedLibraryTrackIds.size() + 1));
    plan.selectedLibraryTrackIds.reserve(plan.selectedLibraryTrackIndices.capacity());

    for (uint32_t index = 0; index < visibleLibraryTrackIds.size(); ++index)
    {
        auto const trackId = visibleLibraryTrackIds[index];
        if (std::find(
                requestedLibraryTrackIds.begin(),
                requestedLibraryTrackIds.end(),
                trackId) == requestedLibraryTrackIds.end())
        {
            continue;
        }

        plan.selectedLibraryTrackIndices.push_back(index);
        plan.selectedLibraryTrackIds.push_back(trackId);
    }

    if (requestedPrimaryLibraryTrackId != 0)
    {
        auto const primaryIt = std::find(
            visibleLibraryTrackIds.begin(),
            visibleLibraryTrackIds.end(),
            requestedPrimaryLibraryTrackId);
        if (primaryIt != visibleLibraryTrackIds.end())
        {
            plan.hasPrimaryLibraryTrack = true;
            plan.primaryLibraryTrackIndex = static_cast<uint32_t>(
                std::distance(visibleLibraryTrackIds.begin(), primaryIt));

            if (std::find(
                    plan.selectedLibraryTrackIds.begin(),
                    plan.selectedLibraryTrackIds.end(),
                    requestedPrimaryLibraryTrackId) == plan.selectedLibraryTrackIds.end())
            {
                plan.selectedLibraryTrackIndices.push_back(plan.primaryLibraryTrackIndex);
                plan.selectedLibraryTrackIds.push_back(requestedPrimaryLibraryTrackId);
            }
        }
    }

    if (!requestedModelPath.empty())
    {
        auto const modelIt = std::find_if(
            visibleModelPaths.begin(),
            visibleModelPaths.end(),
            [&](std::wstring const& candidate)
            {
                return pathMatches(candidate, requestedModelPath);
            });
        if (modelIt != visibleModelPaths.end())
        {
            plan.hasSelectedModel = true;
            plan.selectedModelIndex = static_cast<uint32_t>(
                std::distance(visibleModelPaths.begin(), modelIt));
        }
    }

    return plan;
}
} // namespace Stereo2Spatial
