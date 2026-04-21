#pragma once

#include "NativePlaybackService.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Stereo2Spatial::NativePlaybackDetail
{
enum class ComparisonRoute
{
    SourceLeftBinauralRight,
    BinauralLeftSourceRight,
};

struct ProgressGate
{
    int64_t lastFrame = -1;
    std::chrono::steady_clock::time_point lastEmit{};
};

void EmitProgress(
    NativePlaybackProgressCallback const& progressCallback,
    std::string headline,
    std::string detail,
    std::string phase,
    std::string severity = "info");
int64_t ClampPlaybackFrame(int64_t frame, int64_t totalFrames);
int64_t SecondsToPlaybackFrame(double positionSeconds, uint32_t sampleRate, int64_t totalFrames);
double FramesToPlaybackSeconds(int64_t positionFrames, uint32_t sampleRate);
NativePlaybackProgress MakeTransportProgress(
    std::string headline,
    std::string detail,
    std::string transportState,
    std::string backend,
    std::string layout,
    std::string sessionKind,
    std::string comparisonRouteId,
    int64_t positionFrames,
    int64_t durationFrames,
    uint32_t sampleRate,
    std::string severity = "info");
void EmitTransportProgress(
    NativePlaybackProgressCallback const& progressCallback,
    std::string headline,
    std::string detail,
    std::string transportState,
    std::string backend,
    std::string layout,
    std::string sessionKind,
    std::string comparisonRouteId,
    int64_t positionFrames,
    int64_t durationFrames,
    uint32_t sampleRate,
    std::string severity = "info");
void MaybeEmitTransportProgress(
    NativePlaybackProgressCallback const& progressCallback,
    ProgressGate& gate,
    std::string const& backend,
    std::string const& layout,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    int64_t positionFrames,
    int64_t durationFrames,
    uint32_t sampleRate,
    bool force = false);
void AppendWarning(NativePlaybackResult& result, std::string warning);
bool IsRecoverableAudioError(std::string_view error);
std::string NormalizeComparisonRouteId(std::string routeId);
ComparisonRoute ParseComparisonRouteId(std::string const& routeId);
std::string ToComparisonRouteId(ComparisonRoute route);
ComparisonRoute SwapComparisonRoute(ComparisonRoute route);
ComparisonRoute CurrentComparisonRoute(
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::string const& defaultRouteId);
float ResolvePlaybackGain(NativePlaybackVolumeProvider const& volumeProvider);
std::pair<float, float> ResolveComparisonChannelGains(
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider);
bool IsUnityGain(float gain);
void ApplyGainInPlace(std::vector<float>& samples, float gain);

using NativePlaybackRunner = std::function<NativePlaybackResult(
    NativePlaybackRequest const&,
    std::atomic_bool const&,
    NativePlaybackProgressCallback const&,
    NativePlaybackComparisonRouteProvider const&,
    NativePlaybackVolumeProvider const&,
    NativePlaybackComparisonChannelVolumeProvider const&)>;

NativePlaybackRunner& ActiveNativePlaybackRunner();
} // namespace Stereo2Spatial::NativePlaybackDetail
