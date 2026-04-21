#pragma once

#include "NativePlaybackService.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
enum class NativePlaybackSessionKind
{
    Artifact,
    SourceBinauralCompare,
};

enum class NativePlaybackComparisonRouteId
{
    SourceLeftBinauralRight,
    BinauralLeftSourceRight,
};

enum class NativePlaybackBackendId
{
    Auto,
    Spatial,
    Wasapi,
};

enum class NativePlaybackTransportState
{
    Starting,
    Playing,
    Paused,
    Seeking,
    Stopped,
    Completed,
    Failed,
};

struct ResolvedNativePlaybackRequest
{
    NativePlaybackSessionKind sessionKind = NativePlaybackSessionKind::Artifact;
    std::filesystem::path canonicalAudioPath;
    std::filesystem::path canonicalComparisonSourceAudioPath;
    std::filesystem::path canonicalComparisonBinauralAudioPath;
    std::string comparisonRouteId = "source_left_binaural_right";
    std::string preferredBackend = "auto";
    uint32_t targetSampleRate = 0;
    int64_t startFrame = 0;
};

std::optional<NativePlaybackSessionKind> TryParseNativePlaybackSessionKind(std::string_view token);
std::string NormalizeNativePlaybackComparisonRouteId(std::string routeId);
bool IsComparisonNativePlaybackSessionKind(std::string_view token);
std::string NormalizeNativePlaybackPreferredBackend(std::string preferredBackend);
std::string NativePlaybackSessionKindToken(NativePlaybackSessionKind sessionKind);
std::optional<NativePlaybackComparisonRouteId> TryParseNativePlaybackComparisonRouteId(std::string_view routeId);
std::string_view NativePlaybackComparisonRouteIdToken(NativePlaybackComparisonRouteId routeId);
std::optional<NativePlaybackBackendId> TryParseNativePlaybackBackendId(std::string_view backendId);
std::string_view NativePlaybackBackendIdToken(NativePlaybackBackendId backendId);
std::optional<NativePlaybackTransportState> TryParseNativePlaybackTransportState(std::string_view state);
std::string_view NativePlaybackTransportStateToken(NativePlaybackTransportState state);
bool IsActiveNativePlaybackTransportState(NativePlaybackTransportState state);
bool IsTerminalNativePlaybackTransportState(NativePlaybackTransportState state);
bool IsFailedNativePlaybackProgress(NativePlaybackProgress const& progress);
ResolvedNativePlaybackRequest ResolveNativePlaybackRequest(
    NativePlaybackRequest const& request);
} // namespace Stereo2Spatial
