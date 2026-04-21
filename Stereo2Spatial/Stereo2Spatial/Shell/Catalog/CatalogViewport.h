#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

namespace Stereo2Spatial
{
struct ShellCatalogPageLoadPlan
{
    bool shouldLoad = false;
    uint32_t targetCount = 0;
};

class ShellCatalogViewport
{
  public:
    static uint32_t ClampVisibleCount(
        size_t totalCount,
        uint32_t requestedCount) noexcept;

    static uint32_t ResolveLibraryTrackVisibleCount(
        std::vector<LibraryTrackSnapshot> const& projectedTracks,
        uint32_t currentVisibleCount,
        uint32_t initialVisibleCount,
        int64_t selectedTrackId,
        int64_t nowPlayingTrackId,
        std::vector<int64_t> const& selectedTrackIds);

    static uint32_t ResolveHistoryJobVisibleCount(
        size_t projectedCount,
        uint32_t currentVisibleCount,
        uint32_t initialVisibleCount) noexcept;

    static uint32_t ResolveNextIncrementalVisibleCount(
        uint32_t currentVisibleCount,
        uint32_t initialVisibleCount,
        uint32_t pageIncrement) noexcept;

    static bool ShouldLoadMore(
        bool fullyLoaded,
        uint32_t visibleCount,
        size_t totalProjectedCount,
        bool nearIncrementalLoadThreshold) noexcept;

    static ShellCatalogPageLoadPlan BuildPageLoadPlan(
        bool searchActive,
        size_t totalCount,
        size_t loadedCount,
        uint32_t desiredCount,
        uint32_t pageIncrement) noexcept;

    static bool NeedsProjectedContinuation(
        bool searchActive,
        uint32_t desiredCount,
        size_t projectedCount,
        size_t loadedCount) noexcept;
};
} // namespace Stereo2Spatial
