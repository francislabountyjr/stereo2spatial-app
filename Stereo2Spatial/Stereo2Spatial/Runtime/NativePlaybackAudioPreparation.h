#pragma once

#include "Backend/Audio/AudioFile.h"

#include <cstdint>
#include <filesystem>
#include <optional>

namespace Stereo2Spatial
{
s2s::audio::AudioFileData ReadPlaybackAudioForNativePlayback(
    std::filesystem::path const& canonicalAudioPath,
    char const* description,
    std::optional<uint32_t> targetSampleRate = std::nullopt,
    uint16_t maxChannels = 0);

s2s::audio::AudioFileData ReadComparisonPlaybackAudioForNativePlayback(
    std::filesystem::path const& canonicalAudioPath,
    char const* description,
    std::optional<uint32_t> targetSampleRate = std::nullopt);
} // namespace Stereo2Spatial
