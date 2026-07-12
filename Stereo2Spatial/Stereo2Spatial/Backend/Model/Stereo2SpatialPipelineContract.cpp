#include "Backend/Model/Stereo2SpatialPipelineContract.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>

namespace s2s::model
{
namespace
{

std::string LowercaseAscii(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](const unsigned char ch)
        {
            return static_cast<char>(std::tolower(ch));
        });
    return value;
}

} // namespace

std::string CanonicalizePipelineSolver(const std::string& solver)
{
    const auto normalized = LowercaseAscii(solver.empty() ? "auto" : solver);
    if (normalized == "auto")
    {
        return "heun";
    }
    if (normalized == "midpoint" || normalized == "midpoint-rk2" || normalized == "rk2")
    {
        return "midpoint_rk2";
    }
    if (normalized == "res_6s")
    {
        return "res6s";
    }
    if (normalized == "heun" || normalized == "unipc" || normalized == "euler" ||
        normalized == "midpoint_rk2" || normalized == "res6s")
    {
        return normalized;
    }
    throw std::runtime_error(
        "solver must be one of: auto, heun, unipc, euler, midpoint_rk2, res6s");
}

std::string CanonicalizePipelineSamplingOrder(const std::string& samplingOrder)
{
    auto normalized = LowercaseAscii(samplingOrder.empty() ? "timestep_major" : samplingOrder);
    std::replace(normalized.begin(), normalized.end(), '-', '_');
    if (normalized == "timestep_major" || normalized == "window_major")
    {
        return normalized;
    }
    throw std::runtime_error(
        "sampling order must be one of: timestep_major, window_major");
}

std::tuple<int64_t, int64_t> ResolveChunkFrames(
    const int64_t condLatentFrames,
    const double latentFps,
    const double chunkSeconds,
    const double overlapSeconds)
{
    if (chunkSeconds <= 0.0)
    {
        throw std::runtime_error("chunkSeconds must be > 0");
    }
    if (overlapSeconds < 0.0)
    {
        throw std::runtime_error("overlapSeconds must be >= 0");
    }

    int64_t chunkFrames = std::max<int64_t>(1, static_cast<int64_t>(std::llround(chunkSeconds * latentFps)));
    int64_t overlapFrames = static_cast<int64_t>(std::llround(overlapSeconds * latentFps));
    overlapFrames = std::min(overlapFrames, std::max<int64_t>(0, chunkFrames - 1));

    if (condLatentFrames < chunkFrames)
    {
        chunkFrames = condLatentFrames;
        overlapFrames = 0;
    }
    return {chunkFrames, overlapFrames};
}

std::pair<int64_t, int64_t> ResolveRequestedChunkFrames(
    const int64_t totalFrames,
    const int64_t requestedChunkFrames,
    const int64_t requestedOverlapFrames)
{
    const int64_t requestedWindowFrames =
        requestedChunkFrames > 0 ? requestedChunkFrames : totalFrames;
    if (requestedWindowFrames <= 0)
    {
        throw std::runtime_error("chunkFrames must be > 0");
    }

    int64_t resolvedChunkFrames = requestedWindowFrames;
    int64_t resolvedOverlapFrames = std::clamp<int64_t>(
        requestedOverlapFrames,
        0,
        std::max<int64_t>(0, resolvedChunkFrames - 1));

    if (totalFrames < resolvedChunkFrames)
    {
        resolvedChunkFrames = totalFrames;
        resolvedOverlapFrames = 0;
    }

    return {resolvedChunkFrames, resolvedOverlapFrames};
}

std::vector<FixedInferenceWindowSpec> BuildFixedInferenceWindowSpecs(
    const int64_t totalFrames,
    const int64_t windowFrames,
    const int64_t overlapFrames)
{
    if (totalFrames <= 0)
    {
        throw std::runtime_error("totalFrames must be > 0");
    }
    if (windowFrames <= 0)
    {
        throw std::runtime_error("windowFrames must be > 0");
    }
    if (overlapFrames < 0 || overlapFrames >= windowFrames)
    {
        throw std::runtime_error(
            "overlapFrames must be >= 0 and smaller than windowFrames");
    }

    const int64_t strideFrames = windowFrames - overlapFrames;
    std::vector<FixedInferenceWindowSpec> specs;
    int64_t startFrame = 0;
    int64_t index = 0;
    while (true)
    {
        const int64_t validFrames = std::min(windowFrames, totalFrames - startFrame);
        specs.push_back(FixedInferenceWindowSpec{
            .index = index,
            .startFrame = startFrame,
            .validFrames = validFrames,
            .windowFrames = windowFrames,
            .totalFrames = totalFrames,
        });
        if (startFrame + windowFrames >= totalFrames)
        {
            break;
        }
        startFrame += strideFrames;
        ++index;
    }
    return specs;
}

} // namespace s2s::model
