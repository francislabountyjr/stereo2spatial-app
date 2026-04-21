#include "pch.h"

#include "PlaybackWorkerProtocol.h"

#include "GenerationWorkerProtocol.h"

namespace
{
constexpr std::string_view kHelloMessageType = "hello";
constexpr std::string_view kAckMessageType = "ack";
constexpr std::string_view kErrorMessageType = "error";
constexpr std::string_view kProgressMessageType = "progress";
constexpr std::string_view kResultMessageType = "result";
constexpr std::string_view kPlayMessageType = "play";
constexpr std::string_view kStopMessageType = "stop";
constexpr std::string_view kPauseMessageType = "pause";
constexpr std::string_view kResumeMessageType = "resume";
constexpr std::string_view kSeekMessageType = "seek";
constexpr std::string_view kSetVolumeMessageType = "set_volume";
constexpr std::string_view kSetComparisonChannelVolumesMessageType =
    "set_comparison_channel_volumes";
constexpr std::string_view kSwapComparisonSidesMessageType =
    "swap_comparison_sides";
constexpr std::string_view kShutdownMessageType = "shutdown";

std::string JsonStringValue(
    nlohmann::json const& payload,
    char const* key)
{
    auto const entry = payload.find(key);
    if (entry == payload.end() || !entry->is_string())
    {
        return {};
    }

    return entry->get<std::string>();
}
} // namespace

namespace Stereo2Spatial
{
std::string_view PlaybackWorkerMessageTypeToken(
    PlaybackWorkerMessageType const type)
{
    switch (type)
    {
    case PlaybackWorkerMessageType::Hello:
        return kHelloMessageType;
    case PlaybackWorkerMessageType::Ack:
        return kAckMessageType;
    case PlaybackWorkerMessageType::Error:
        return kErrorMessageType;
    case PlaybackWorkerMessageType::Progress:
        return kProgressMessageType;
    case PlaybackWorkerMessageType::Result:
        return kResultMessageType;
    case PlaybackWorkerMessageType::Play:
        return kPlayMessageType;
    case PlaybackWorkerMessageType::Stop:
        return kStopMessageType;
    case PlaybackWorkerMessageType::Pause:
        return kPauseMessageType;
    case PlaybackWorkerMessageType::Resume:
        return kResumeMessageType;
    case PlaybackWorkerMessageType::Seek:
        return kSeekMessageType;
    case PlaybackWorkerMessageType::SetVolume:
        return kSetVolumeMessageType;
    case PlaybackWorkerMessageType::SetComparisonChannelVolumes:
        return kSetComparisonChannelVolumesMessageType;
    case PlaybackWorkerMessageType::SwapComparisonSides:
        return kSwapComparisonSidesMessageType;
    case PlaybackWorkerMessageType::Shutdown:
        return kShutdownMessageType;
    default:
        throw std::runtime_error("Unsupported playback worker message type.");
    }
}

std::optional<PlaybackWorkerMessageType> TryParsePlaybackWorkerMessageType(
    std::string_view const token)
{
    if (token == kHelloMessageType)
    {
        return PlaybackWorkerMessageType::Hello;
    }
    if (token == kAckMessageType)
    {
        return PlaybackWorkerMessageType::Ack;
    }
    if (token == kErrorMessageType)
    {
        return PlaybackWorkerMessageType::Error;
    }
    if (token == kProgressMessageType)
    {
        return PlaybackWorkerMessageType::Progress;
    }
    if (token == kResultMessageType)
    {
        return PlaybackWorkerMessageType::Result;
    }
    if (token == kPlayMessageType)
    {
        return PlaybackWorkerMessageType::Play;
    }
    if (token == kStopMessageType)
    {
        return PlaybackWorkerMessageType::Stop;
    }
    if (token == kPauseMessageType)
    {
        return PlaybackWorkerMessageType::Pause;
    }
    if (token == kResumeMessageType)
    {
        return PlaybackWorkerMessageType::Resume;
    }
    if (token == kSeekMessageType)
    {
        return PlaybackWorkerMessageType::Seek;
    }
    if (token == kSetVolumeMessageType)
    {
        return PlaybackWorkerMessageType::SetVolume;
    }
    if (token == kSetComparisonChannelVolumesMessageType)
    {
        return PlaybackWorkerMessageType::SetComparisonChannelVolumes;
    }
    if (token == kSwapComparisonSidesMessageType)
    {
        return PlaybackWorkerMessageType::SwapComparisonSides;
    }
    if (token == kShutdownMessageType)
    {
        return PlaybackWorkerMessageType::Shutdown;
    }

    return std::nullopt;
}

nlohmann::json SerializePlaybackWorkerHello()
{
    return {
        {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Hello))},
        {"protocol_version", kPlaybackWorkerProtocolVersion},
    };
}

nlohmann::json SerializeNativePlaybackRequestPayload(
    NativePlaybackRequest const& request)
{
    return {
        {"audio_path", PathToUtf8(request.audioPath)},
        {"comparison_source_audio_path", PathToUtf8(request.comparisonSourceAudioPath)},
        {"comparison_binaural_audio_path", PathToUtf8(request.comparisonBinauralAudioPath)},
        {"comparison_route_id", request.comparisonRouteId},
        {"preferred_backend", request.preferredBackend},
        {"target_sample_rate", request.targetSampleRate},
        {"start_frame", request.startFrame},
    };
}

NativePlaybackRequest DeserializeNativePlaybackRequestPayload(
    nlohmann::json const& payload)
{
    NativePlaybackRequest request;
    request.audioPath = PathFromUtf8(JsonStringValue(payload, "audio_path"));
    request.comparisonSourceAudioPath = PathFromUtf8(
        JsonStringValue(payload, "comparison_source_audio_path"));
    request.comparisonBinauralAudioPath = PathFromUtf8(
        JsonStringValue(payload, "comparison_binaural_audio_path"));
    request.comparisonRouteId = JsonStringValue(payload, "comparison_route_id");
    request.preferredBackend = JsonStringValue(payload, "preferred_backend");
    request.targetSampleRate = payload.value("target_sample_rate", 0u);
    request.startFrame = payload.value("start_frame", static_cast<int64_t>(0));
    return request;
}

nlohmann::json SerializeNativePlaybackProgressPayload(
    NativePlaybackProgress const& progress)
{
    return {
        {"headline", progress.headline},
        {"detail", progress.detail},
        {"phase", progress.phase},
        {"severity", progress.severity},
        {"transport_state", progress.transportState},
        {"backend", progress.backend},
        {"layout", progress.layout},
        {"session_kind", progress.sessionKind},
        {"comparison_route_id", progress.comparisonRouteId},
        {"sample_rate", progress.sampleRate},
        {"position_frames", progress.positionFrames},
        {"duration_frames", progress.durationFrames},
        {"position_seconds", progress.positionSeconds},
        {"duration_seconds", progress.durationSeconds},
        {"can_pause", progress.canPause},
        {"can_resume", progress.canResume},
        {"can_seek", progress.canSeek},
        {"can_stop", progress.canStop},
    };
}

NativePlaybackProgress DeserializeNativePlaybackProgressPayload(
    nlohmann::json const& payload)
{
    NativePlaybackProgress progress;
    progress.headline = JsonStringValue(payload, "headline");
    progress.detail = JsonStringValue(payload, "detail");
    progress.phase = JsonStringValue(payload, "phase");
    progress.severity = JsonStringValue(payload, "severity");
    progress.transportState = JsonStringValue(payload, "transport_state");
    progress.backend = JsonStringValue(payload, "backend");
    progress.layout = JsonStringValue(payload, "layout");
    progress.sessionKind = JsonStringValue(payload, "session_kind");
    progress.comparisonRouteId = JsonStringValue(payload, "comparison_route_id");
    progress.sampleRate = payload.value("sample_rate", 0u);
    progress.positionFrames = payload.value("position_frames", static_cast<int64_t>(0));
    progress.durationFrames = payload.value("duration_frames", static_cast<int64_t>(0));
    progress.positionSeconds = payload.value("position_seconds", 0.0);
    progress.durationSeconds = payload.value("duration_seconds", 0.0);
    progress.canPause = payload.value("can_pause", false);
    progress.canResume = payload.value("can_resume", false);
    progress.canSeek = payload.value("can_seek", false);
    progress.canStop = payload.value("can_stop", false);
    return progress;
}

nlohmann::json SerializeNativePlaybackResultPayload(
    NativePlaybackResult const& result)
{
    return {
        {"canonical_audio_path", PathToUtf8(result.canonicalAudioPath)},
        {"backend", result.backend},
        {"layout", result.layout},
        {"session_kind", result.sessionKind},
        {"comparison_route_id", result.comparisonRouteId},
        {"used_backend_fallback", result.usedBackendFallback},
        {"stopped", result.stopped},
        {"sample_rate", result.sampleRate},
        {"channel_count", result.channelCount},
        {"frame_count", result.frameCount},
        {"playback_position_frames", result.playbackPositionFrames},
        {"duration_seconds", result.durationSeconds},
        {"playback_position_seconds", result.playbackPositionSeconds},
        {"warnings", result.warnings},
    };
}

NativePlaybackResult DeserializeNativePlaybackResultPayload(
    nlohmann::json const& payload)
{
    NativePlaybackResult result;
    result.canonicalAudioPath = PathFromUtf8(
        JsonStringValue(payload, "canonical_audio_path"));
    result.backend = JsonStringValue(payload, "backend");
    result.layout = JsonStringValue(payload, "layout");
    result.sessionKind = JsonStringValue(payload, "session_kind");
    result.comparisonRouteId = JsonStringValue(payload, "comparison_route_id");
    result.usedBackendFallback = payload.value("used_backend_fallback", false);
    result.stopped = payload.value("stopped", false);
    result.sampleRate = payload.value("sample_rate", static_cast<int64_t>(0));
    result.channelCount = payload.value("channel_count", static_cast<int64_t>(0));
    result.frameCount = payload.value("frame_count", static_cast<int64_t>(0));
    result.playbackPositionFrames = payload.value(
        "playback_position_frames",
        static_cast<int64_t>(0));
    result.durationSeconds = payload.value("duration_seconds", 0.0);
    result.playbackPositionSeconds = payload.value("playback_position_seconds", 0.0);
    if (auto const warnings = payload.find("warnings");
        warnings != payload.end() && warnings->is_array())
    {
        result.warnings = warnings->get<std::vector<std::string>>();
    }
    return result;
}
} // namespace Stereo2Spatial
