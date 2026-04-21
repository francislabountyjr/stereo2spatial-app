#include "Shell/Catalog/CatalogViewport.h"

#include <algorithm>

namespace Stereo2Spatial
{
uint32_t ShellCatalogViewport::ClampVisibleCount(
    size_t const totalCount,
    uint32_t const requestedCount) noexcept
{
    return static_cast<uint32_t>(std::min<size_t>(totalCount, requestedCount));
}

uint32_t ShellCatalogViewport::ResolveLibraryTrackVisibleCount(
    std::vector<LibraryTrackSnapshot> const& projectedTracks,
    uint32_t const currentVisibleCount,
    uint32_t const initialVisibleCount,
    int64_t const selectedTrackId,
    int64_t const nowPlayingTrackId,
    std::vector<int64_t> const& selectedTrackIds)
{
    auto desiredVisibleCount = ClampVisibleCount(
        projectedTracks.size(),
        currentVisibleCount == 0
            ? initialVisibleCount
            : currentVisibleCount);
    auto const ensureTrackVisible =
        [&](int64_t const trackId)
    {
        if (trackId == 0)
        {
            return;
        }

        for (size_t index = 0; index < projectedTracks.size(); ++index)
        {
            if (projectedTracks[index].trackId == trackId)
            {
                desiredVisibleCount = std::max(
                    desiredVisibleCount,
                    static_cast<uint32_t>(index + 1));
                break;
            }
        }
    };

    ensureTrackVisible(selectedTrackId);
    ensureTrackVisible(nowPlayingTrackId);
    for (auto const trackId : selectedTrackIds)
    {
        ensureTrackVisible(trackId);
    }

    return ClampVisibleCount(projectedTracks.size(), desiredVisibleCount);
}

uint32_t ShellCatalogViewport::ResolveHistoryJobVisibleCount(
    size_t const projectedCount,
    uint32_t const currentVisibleCount,
    uint32_t const initialVisibleCount) noexcept
{
    return ClampVisibleCount(
        projectedCount,
        currentVisibleCount == 0
            ? initialVisibleCount
            : currentVisibleCount);
}

uint32_t ShellCatalogViewport::ResolveNextIncrementalVisibleCount(
    uint32_t const currentVisibleCount,
    uint32_t const initialVisibleCount,
    uint32_t const pageIncrement) noexcept
{
    return currentVisibleCount == 0
               ? initialVisibleCount
               : currentVisibleCount + pageIncrement;
}

bool ShellCatalogViewport::ShouldLoadMore(
    bool const fullyLoaded,
    uint32_t const visibleCount,
    size_t const totalProjectedCount,
    bool const nearIncrementalLoadThreshold) noexcept
{
    if (!nearIncrementalLoadThreshold)
    {
        return false;
    }

    return !fullyLoaded || visibleCount < totalProjectedCount;
}

ShellCatalogPageLoadPlan ShellCatalogViewport::BuildPageLoadPlan(
    bool const searchActive,
    size_t const totalCount,
    size_t const loadedCount,
    uint32_t const desiredCount,
    uint32_t const pageIncrement) noexcept
{
    auto const targetCount = searchActive
                                 ? ClampVisibleCount(
                                       totalCount,
                                       static_cast<uint32_t>(loadedCount + pageIncrement))
                                 : ClampVisibleCount(
                                       totalCount,
                                       desiredCount);
    if (targetCount <= loadedCount)
    {
        return {};
    }

    return ShellCatalogPageLoadPlan{
        .shouldLoad = true,
        .targetCount = targetCount,
    };
}

bool ShellCatalogViewport::NeedsProjectedContinuation(
    bool const searchActive,
    uint32_t const desiredCount,
    size_t const projectedCount,
    size_t const loadedCount) noexcept
{
    return searchActive
               ? desiredCount > projectedCount
               : desiredCount > loadedCount;
}
} // namespace Stereo2Spatial
