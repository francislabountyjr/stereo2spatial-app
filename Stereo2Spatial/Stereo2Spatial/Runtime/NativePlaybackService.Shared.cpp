#include "pch.h"

#include "NativePlaybackService.Shared.h"

#include "NativePlaybackRequestContract.h"

#include <algorithm>
#include <cmath>

namespace Stereo2Spatial::NativePlaybackDetail
{
void EmitProgress(
    NativePlaybackProgressCallback const& progressCallback,
    std::string headline,
    std::string detail,
    std::string phase,
    std::string severity)
{
    if (!progressCallback)
    {
        return;
    }

    progressCallback({
        .headline = std::move(headline),
        .detail = std::move(detail),
        .phase = std::move(phase),
        .severity = std::move(severity),
    });
}

int64_t ClampPlaybackFrame(int64_t const frame, int64_t const totalFrames)
{
    return std::clamp<int64_t>(frame, 0, std::max<int64_t>(totalFrames, 0));
}

int64_t SecondsToPlaybackFrame(double const positionSeconds, uint32_t const sampleRate, int64_t const totalFrames)
{
    if (sampleRate == 0)
    {
        return 0;
    }

    auto const clampedSeconds = std::max(0.0, positionSeconds);
    auto const requestedFrame = static_cast<int64_t>(std::llround(clampedSeconds * static_cast<double>(sampleRate)));
    return ClampPlaybackFrame(requestedFrame, totalFrames);
}

double FramesToPlaybackSeconds(int64_t const positionFrames, uint32_t const sampleRate)
{
    if (sampleRate == 0)
    {
        return 0.0;
    }

    return static_cast<double>(positionFrames) / static_cast<double>(sampleRate);
}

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
    std::string severity)
{
    auto const normalizedState = transportState;
    auto const parsedState =
        Stereo2Spatial::TryParseNativePlaybackTransportState(normalizedState);
    return NativePlaybackProgress{
        .headline = std::move(headline),
        .detail = std::move(detail),
        .phase = "playback",
        .severity = std::move(severity),
        .transportState = normalizedState,
        .backend = std::move(backend),
        .layout = std::move(layout),
        .sessionKind = std::move(sessionKind),
        .comparisonRouteId = std::move(comparisonRouteId),
        .sampleRate = sampleRate,
        .positionFrames = positionFrames,
        .durationFrames = durationFrames,
        .positionSeconds = FramesToPlaybackSeconds(positionFrames, sampleRate),
        .durationSeconds = FramesToPlaybackSeconds(durationFrames, sampleRate),
        .canPause =
            parsedState.has_value() &&
            *parsedState == NativePlaybackTransportState::Playing,
        .canResume =
            parsedState.has_value() &&
            *parsedState == NativePlaybackTransportState::Paused,
        .canSeek =
            parsedState.has_value() &&
            (*parsedState == NativePlaybackTransportState::Playing ||
             *parsedState == NativePlaybackTransportState::Paused ||
             *parsedState == NativePlaybackTransportState::Seeking),
        .canStop =
            parsedState.has_value() &&
            (*parsedState == NativePlaybackTransportState::Playing ||
             *parsedState == NativePlaybackTransportState::Paused ||
             *parsedState == NativePlaybackTransportState::Seeking),
    };
}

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
    std::string severity)
{
    if (!progressCallback)
    {
        return;
    }

    progressCallback(MakeTransportProgress(
        std::move(headline),
        std::move(detail),
        std::move(transportState),
        std::move(backend),
        std::move(layout),
        std::move(sessionKind),
        std::move(comparisonRouteId),
        positionFrames,
        durationFrames,
        sampleRate,
        std::move(severity)));
}

void MaybeEmitTransportProgress(
    NativePlaybackProgressCallback const& progressCallback,
    ProgressGate& gate,
    std::string const& backend,
    std::string const& layout,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    int64_t const positionFrames,
    int64_t const durationFrames,
    uint32_t const sampleRate,
    bool const force)
{
    auto const now = std::chrono::steady_clock::now();
    if (!force &&
        gate.lastFrame == positionFrames &&
        now - gate.lastEmit < std::chrono::milliseconds(250))
    {
        return;
    }

    gate.lastFrame = positionFrames;
    gate.lastEmit = now;
    EmitTransportProgress(
        progressCallback,
        "Playback Progress",
        "Rendering on the dedicated playback backend.",
        std::string(NativePlaybackTransportStateToken(
            NativePlaybackTransportState::Playing)),
        backend,
        layout,
        sessionKind,
        comparisonRouteId,
        positionFrames,
        durationFrames,
        sampleRate);
}

void AppendWarning(NativePlaybackResult& result, std::string warning)
{
    if (!warning.empty())
    {
        result.warnings.push_back(std::move(warning));
    }
}

bool IsRecoverableAudioError(std::string_view const error)
{
    return error.find("AUDCLNT_E_DEVICE_INVALIDATED") != std::string_view::npos ||
           error.find("AUDCLNT_E_RESOURCES_INVALIDATED") != std::string_view::npos ||
           error.find("AUDCLNT_E_SERVICE_NOT_RUNNING") != std::string_view::npos ||
           error.find("timed out") != std::string_view::npos;
}

std::string NormalizeComparisonRouteId(std::string routeId)
{
    return Stereo2Spatial::NormalizeNativePlaybackComparisonRouteId(std::move(routeId));
}

ComparisonRoute ParseComparisonRouteId(std::string const& routeId)
{
    auto const parsedRoute =
        Stereo2Spatial::TryParseNativePlaybackComparisonRouteId(routeId);
    return parsedRoute.has_value() &&
                   *parsedRoute == NativePlaybackComparisonRouteId::BinauralLeftSourceRight
               ? ComparisonRoute::BinauralLeftSourceRight
               : ComparisonRoute::SourceLeftBinauralRight;
}

std::string ToComparisonRouteId(ComparisonRoute const route)
{
    return std::string(NativePlaybackComparisonRouteIdToken(
        route == ComparisonRoute::BinauralLeftSourceRight
            ? NativePlaybackComparisonRouteId::BinauralLeftSourceRight
            : NativePlaybackComparisonRouteId::SourceLeftBinauralRight));
}

ComparisonRoute SwapComparisonRoute(ComparisonRoute const route)
{
    return route == ComparisonRoute::SourceLeftBinauralRight
               ? ComparisonRoute::BinauralLeftSourceRight
               : ComparisonRoute::SourceLeftBinauralRight;
}

ComparisonRoute CurrentComparisonRoute(
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::string const& defaultRouteId)
{
    if (!comparisonRouteProvider)
    {
        return ParseComparisonRouteId(defaultRouteId);
    }

    return ParseComparisonRouteId(comparisonRouteProvider());
}

float ResolvePlaybackGain(NativePlaybackVolumeProvider const& volumeProvider)
{
    auto volume = volumeProvider ? volumeProvider() : 1.0;
    if (!std::isfinite(volume))
    {
        volume = 1.0;
    }

    return static_cast<float>(std::clamp(volume, 0.0, 1.0));
}

std::pair<float, float> ResolveComparisonChannelGains(
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider)
{
    auto comparisonVolumes = comparisonChannelVolumeProvider
                                 ? comparisonChannelVolumeProvider()
                                 : std::pair<double, double>{1.0, 1.0};

    auto leftVolume = comparisonVolumes.first;
    if (!std::isfinite(leftVolume))
    {
        leftVolume = 1.0;
    }

    auto rightVolume = comparisonVolumes.second;
    if (!std::isfinite(rightVolume))
    {
        rightVolume = 1.0;
    }

    return {
        static_cast<float>(std::clamp(leftVolume, 0.0, 2.0)),
        static_cast<float>(std::clamp(rightVolume, 0.0, 2.0)),
    };
}

bool IsUnityGain(float const gain)
{
    return std::abs(gain - 1.0f) < 0.0001f;
}

void ApplyGainInPlace(std::vector<float>& samples, float const gain)
{
    if (IsUnityGain(gain))
    {
        return;
    }

    for (auto& sample : samples)
    {
        sample *= gain;
    }
}
} // namespace Stereo2Spatial::NativePlaybackDetail
