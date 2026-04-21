#pragma once

#include "Runtime/NativePlaybackService.h"

#include <nlohmann/json.hpp>

#include <optional>
#include <string_view>

namespace Stereo2Spatial
{
inline constexpr uint32_t kPlaybackWorkerProtocolVersion = 1;

enum class PlaybackWorkerMessageType
{
    Hello,
    Ack,
    Error,
    Progress,
    Result,
    Play,
    Stop,
    Pause,
    Resume,
    Seek,
    SetVolume,
    SetComparisonChannelVolumes,
    SwapComparisonSides,
    Shutdown,
};

std::string_view PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType type);
std::optional<PlaybackWorkerMessageType> TryParsePlaybackWorkerMessageType(std::string_view token);

nlohmann::json SerializePlaybackWorkerHello();

nlohmann::json SerializeNativePlaybackRequestPayload(
    NativePlaybackRequest const& request);
NativePlaybackRequest DeserializeNativePlaybackRequestPayload(
    nlohmann::json const& payload);

nlohmann::json SerializeNativePlaybackProgressPayload(
    NativePlaybackProgress const& progress);
NativePlaybackProgress DeserializeNativePlaybackProgressPayload(
    nlohmann::json const& payload);

nlohmann::json SerializeNativePlaybackResultPayload(
    NativePlaybackResult const& result);
NativePlaybackResult DeserializeNativePlaybackResultPayload(
    nlohmann::json const& payload);
} // namespace Stereo2Spatial
