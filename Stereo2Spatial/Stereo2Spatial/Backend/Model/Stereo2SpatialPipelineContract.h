#pragma once

#include <cstdint>
#include <string>
#include <tuple>
#include <utility>

namespace s2s::model
{

std::string CanonicalizePipelineSolver(const std::string& solver);

std::tuple<int64_t, int64_t> ResolveChunkFrames(
    int64_t condLatentFrames,
    double latentFps,
    double chunkSeconds,
    double overlapSeconds);

std::pair<int64_t, int64_t> ResolveRequestedChunkFrames(
    int64_t totalFrames,
    int64_t requestedChunkFrames,
    int64_t requestedOverlapFrames);

} // namespace s2s::model
