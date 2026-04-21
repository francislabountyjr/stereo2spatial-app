#include "NativePlaybackRequestContract.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
namespace fs = std::filesystem;

constexpr std::string_view kArtifactSessionToken = "artifact";
constexpr std::string_view kComparisonSessionToken = "source_binaural_compare";
constexpr std::string_view kDefaultComparisonRouteId = "source_left_binaural_right";
constexpr std::string_view kAlternateComparisonRouteId = "binaural_left_source_right";
constexpr std::string_view kAutoBackend = "auto";
constexpr std::string_view kSpatialBackend = "spatial";
constexpr std::string_view kWasapiBackend = "wasapi";

std::string Lowercase(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        });
    return value;
}

fs::path CanonicalExistingPath(fs::path const& path, char const* description)
{
    if (path.empty())
    {
        throw std::runtime_error(std::string(description) + " path must not be empty.");
    }
    if (!fs::exists(path))
    {
        throw std::runtime_error(std::string(description) + " path does not exist: " + path.string());
    }

    return fs::weakly_canonical(path);
}

fs::path CanonicalExistingFile(fs::path const& path, char const* description)
{
    auto const canonicalPath = CanonicalExistingPath(path, description);
    if (!fs::is_regular_file(canonicalPath))
    {
        throw std::runtime_error(std::string(description) + " path must resolve to a file.");
    }

    return canonicalPath;
}

bool IsSupportedComparisonRouteId(std::string_view routeId)
{
    return Stereo2Spatial::TryParseNativePlaybackComparisonRouteId(routeId).has_value();
}

bool IsSupportedPreferredBackend(std::string_view preferredBackend)
{
    return Stereo2Spatial::TryParseNativePlaybackBackendId(preferredBackend).has_value();
}
} // namespace

namespace Stereo2Spatial
{
std::optional<NativePlaybackSessionKind> TryParseNativePlaybackSessionKind(
    std::string_view const token)
{
    if (token == kArtifactSessionToken)
    {
        return NativePlaybackSessionKind::Artifact;
    }

    if (token == kComparisonSessionToken)
    {
        return NativePlaybackSessionKind::SourceBinauralCompare;
    }

    return std::nullopt;
}

std::string NormalizeNativePlaybackComparisonRouteId(std::string routeId)
{
    auto normalizedRouteId = Lowercase(std::move(routeId));
    if (normalizedRouteId.empty())
    {
        return std::string(kDefaultComparisonRouteId);
    }

    auto const route = TryParseNativePlaybackComparisonRouteId(normalizedRouteId);
    if (route.has_value())
    {
        return std::string(NativePlaybackComparisonRouteIdToken(*route));
    }

    return normalizedRouteId;
}

bool IsComparisonNativePlaybackSessionKind(std::string_view const token)
{
    auto const sessionKind = TryParseNativePlaybackSessionKind(token);
    return sessionKind.has_value() &&
           *sessionKind == NativePlaybackSessionKind::SourceBinauralCompare;
}

std::string NormalizeNativePlaybackPreferredBackend(std::string preferredBackend)
{
    auto normalizedBackend = Lowercase(std::move(preferredBackend));
    if (normalizedBackend.empty())
    {
        return std::string(kAutoBackend);
    }

    auto const backend = TryParseNativePlaybackBackendId(normalizedBackend);
    if (backend.has_value())
    {
        return std::string(NativePlaybackBackendIdToken(*backend));
    }

    return normalizedBackend;
}

std::string NativePlaybackSessionKindToken(NativePlaybackSessionKind const sessionKind)
{
    switch (sessionKind)
    {
    case NativePlaybackSessionKind::Artifact:
        return std::string(kArtifactSessionToken);
    case NativePlaybackSessionKind::SourceBinauralCompare:
        return std::string(kComparisonSessionToken);
    default:
        throw std::runtime_error("Unsupported native playback session kind.");
    }
}

std::optional<NativePlaybackComparisonRouteId> TryParseNativePlaybackComparisonRouteId(
    std::string_view const routeId)
{
    auto const normalizedRouteId = Lowercase(std::string(routeId));
    if (normalizedRouteId == kDefaultComparisonRouteId)
    {
        return NativePlaybackComparisonRouteId::SourceLeftBinauralRight;
    }

    if (normalizedRouteId == kAlternateComparisonRouteId)
    {
        return NativePlaybackComparisonRouteId::BinauralLeftSourceRight;
    }

    return std::nullopt;
}

std::string_view NativePlaybackComparisonRouteIdToken(
    NativePlaybackComparisonRouteId const routeId)
{
    switch (routeId)
    {
    case NativePlaybackComparisonRouteId::SourceLeftBinauralRight:
        return kDefaultComparisonRouteId;
    case NativePlaybackComparisonRouteId::BinauralLeftSourceRight:
        return kAlternateComparisonRouteId;
    default:
        throw std::runtime_error("Unsupported native playback comparison route.");
    }
}

std::optional<NativePlaybackBackendId> TryParseNativePlaybackBackendId(
    std::string_view const backendId)
{
    auto const normalizedBackend = Lowercase(std::string(backendId));
    if (normalizedBackend == kAutoBackend)
    {
        return NativePlaybackBackendId::Auto;
    }

    if (normalizedBackend == kSpatialBackend)
    {
        return NativePlaybackBackendId::Spatial;
    }

    if (normalizedBackend == kWasapiBackend)
    {
        return NativePlaybackBackendId::Wasapi;
    }

    return std::nullopt;
}

std::string_view NativePlaybackBackendIdToken(
    NativePlaybackBackendId const backendId)
{
    switch (backendId)
    {
    case NativePlaybackBackendId::Auto:
        return kAutoBackend;
    case NativePlaybackBackendId::Spatial:
        return kSpatialBackend;
    case NativePlaybackBackendId::Wasapi:
        return kWasapiBackend;
    default:
        throw std::runtime_error("Unsupported native playback backend.");
    }
}

std::optional<NativePlaybackTransportState> TryParseNativePlaybackTransportState(
    std::string_view const state)
{
    auto const normalizedState = Lowercase(std::string(state));
    if (normalizedState == "starting")
    {
        return NativePlaybackTransportState::Starting;
    }

    if (normalizedState == "playing")
    {
        return NativePlaybackTransportState::Playing;
    }

    if (normalizedState == "paused")
    {
        return NativePlaybackTransportState::Paused;
    }

    if (normalizedState == "seeking")
    {
        return NativePlaybackTransportState::Seeking;
    }

    if (normalizedState == "stopped")
    {
        return NativePlaybackTransportState::Stopped;
    }

    if (normalizedState == "completed")
    {
        return NativePlaybackTransportState::Completed;
    }

    if (normalizedState == "failed")
    {
        return NativePlaybackTransportState::Failed;
    }

    return std::nullopt;
}

std::string_view NativePlaybackTransportStateToken(
    NativePlaybackTransportState const state)
{
    switch (state)
    {
    case NativePlaybackTransportState::Starting:
        return "starting";
    case NativePlaybackTransportState::Playing:
        return "playing";
    case NativePlaybackTransportState::Paused:
        return "paused";
    case NativePlaybackTransportState::Seeking:
        return "seeking";
    case NativePlaybackTransportState::Stopped:
        return "stopped";
    case NativePlaybackTransportState::Completed:
        return "completed";
    case NativePlaybackTransportState::Failed:
        return "failed";
    default:
        throw std::runtime_error("Unsupported native playback transport state.");
    }
}

bool IsActiveNativePlaybackTransportState(
    NativePlaybackTransportState const state)
{
    return state == NativePlaybackTransportState::Playing ||
           state == NativePlaybackTransportState::Paused ||
           state == NativePlaybackTransportState::Seeking ||
           state == NativePlaybackTransportState::Starting;
}

bool IsTerminalNativePlaybackTransportState(
    NativePlaybackTransportState const state)
{
    return state == NativePlaybackTransportState::Stopped ||
           state == NativePlaybackTransportState::Completed ||
           state == NativePlaybackTransportState::Failed;
}

bool IsFailedNativePlaybackProgress(
    NativePlaybackProgress const& progress)
{
    auto const transportState =
        TryParseNativePlaybackTransportState(progress.transportState);
    return (transportState.has_value() &&
            *transportState == NativePlaybackTransportState::Failed) ||
           progress.headline == "Playback Failed";
}

ResolvedNativePlaybackRequest ResolveNativePlaybackRequest(
    NativePlaybackRequest const& request)
{
    auto const hasArtifactAudio = !request.audioPath.empty();
    auto const hasComparisonSource = !request.comparisonSourceAudioPath.empty();
    auto const hasComparisonBinaural = !request.comparisonBinauralAudioPath.empty();
    auto const hasComparisonAudio = hasComparisonSource || hasComparisonBinaural;

    if (hasArtifactAudio && hasComparisonAudio)
    {
        throw std::runtime_error(
            "Playback request must be either artifact playback or source/binaural comparison playback, not both.");
    }
    if (hasComparisonSource != hasComparisonBinaural)
    {
        throw std::runtime_error(
            "Comparison playback requires both the source track and the binaural artifact.");
    }
    if (!hasArtifactAudio && !hasComparisonAudio)
    {
        throw std::runtime_error(
            "Playback request must include either an artifact audio path or both comparison audio paths.");
    }

    ResolvedNativePlaybackRequest resolved;
    resolved.startFrame = request.startFrame;
    resolved.targetSampleRate = request.targetSampleRate;
    resolved.comparisonRouteId = NormalizeNativePlaybackComparisonRouteId(request.comparisonRouteId);
    resolved.preferredBackend = NormalizeNativePlaybackPreferredBackend(request.preferredBackend);

    if (!IsSupportedComparisonRouteId(resolved.comparisonRouteId))
    {
        throw std::runtime_error(
            "Comparison route must be 'source_left_binaural_right' or 'binaural_left_source_right'.");
    }
    if (!IsSupportedPreferredBackend(resolved.preferredBackend))
    {
        throw std::runtime_error(
            "Preferred playback backend must be 'auto', 'spatial', or 'wasapi'.");
    }

    if (hasArtifactAudio)
    {
        resolved.sessionKind = NativePlaybackSessionKind::Artifact;
        resolved.canonicalAudioPath = CanonicalExistingFile(request.audioPath, "Playback audio");
        return resolved;
    }

    if (resolved.targetSampleRate != 0)
    {
        throw std::runtime_error(
            "Comparison playback does not support target sample-rate overrides.");
    }

    resolved.sessionKind = NativePlaybackSessionKind::SourceBinauralCompare;
    resolved.canonicalComparisonSourceAudioPath =
        CanonicalExistingFile(request.comparisonSourceAudioPath, "Comparison source audio");
    resolved.canonicalComparisonBinauralAudioPath =
        CanonicalExistingFile(request.comparisonBinauralAudioPath, "Comparison binaural audio");
    return resolved;
}
} // namespace Stereo2Spatial
