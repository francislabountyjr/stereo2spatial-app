#pragma once

#include <cstdint>

namespace s2s::model
{

inline constexpr int64_t kDefaultInferenceChunkSeconds = 10;
inline constexpr int64_t kDefaultInferenceOverlapSeconds = 2;
inline constexpr int64_t kDefaultInferenceLatentFps = 50;
inline constexpr int64_t kDefaultInferenceChunkFrames =
    kDefaultInferenceChunkSeconds * kDefaultInferenceLatentFps;
inline constexpr int64_t kDefaultInferenceOverlapFrames =
    kDefaultInferenceOverlapSeconds * kDefaultInferenceLatentFps;
inline constexpr int64_t kDefaultInferenceSolverSteps = 64;
inline constexpr const char* kDefaultInferenceSolver = "heun";
inline constexpr int64_t kDefaultInferenceSeed = 1337;
inline constexpr int64_t kMinimumInferenceSeed = 0;
inline constexpr int64_t kMaximumInferenceSeed = 2147483647;
inline constexpr double kDefaultEarVaeEncodeChunkSecMinimum = 8.0;
inline constexpr double kDefaultEarVaeEncodeChunkSecLowVram = 10.0;
inline constexpr double kDefaultEarVaeEncodeChunkSecMediumVram = 14.0;
inline constexpr double kDefaultEarVaeEncodeChunkSecHighVram = 20.0;
inline constexpr double kDefaultEarVaeEncodeChunkSecVeryHighVram = 30.0;
inline constexpr double kDefaultEarVaeEncodeOverlapSec = 2.0;
inline constexpr int64_t kDefaultEarVaeDecodeChunkFramesMinimum = 512;
inline constexpr int64_t kDefaultEarVaeDecodeChunkFramesLowVram = 768;
inline constexpr int64_t kDefaultEarVaeDecodeChunkFramesMediumVram = 1024;
inline constexpr int64_t kDefaultEarVaeDecodeChunkFramesHighVram = 1536;
inline constexpr int64_t kDefaultEarVaeDecodeChunkFramesVeryHighVram = 2048;

static_assert(kDefaultInferenceChunkFrames == 500);
static_assert(kDefaultInferenceOverlapFrames == 100);

} // namespace s2s::model
