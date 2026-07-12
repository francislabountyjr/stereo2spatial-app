#pragma once

#include <cstdint>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace s2s::model
{

std::string CanonicalizePipelineSolver(const std::string& solver);

std::string CanonicalizePipelineSamplingOrder(const std::string& samplingOrder);

struct FixedInferenceWindowSpec
{
    int64_t index = 0;
    int64_t startFrame = 0;
    int64_t validFrames = 0;
    int64_t windowFrames = 0;
    int64_t totalFrames = 0;

    [[nodiscard]] int64_t EndFrame() const noexcept
    {
        return startFrame + validFrames;
    }

    [[nodiscard]] int64_t PaddedFrames() const noexcept
    {
        return windowFrames - validFrames;
    }
};

std::tuple<int64_t, int64_t> ResolveChunkFrames(
    int64_t condLatentFrames,
    double latentFps,
    double chunkSeconds,
    double overlapSeconds);

std::pair<int64_t, int64_t> ResolveRequestedChunkFrames(
    int64_t totalFrames,
    int64_t requestedChunkFrames,
    int64_t requestedOverlapFrames);

std::vector<FixedInferenceWindowSpec> BuildFixedInferenceWindowSpecs(
    int64_t totalFrames,
    int64_t windowFrames,
    int64_t overlapFrames);

} // namespace s2s::model
