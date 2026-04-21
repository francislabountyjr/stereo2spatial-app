#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace s2s::audio
{

struct AudioFileProbe
{
    std::filesystem::path canonicalPath;
    std::string formatName;
    std::wstring title;
    std::wstring artist;
    std::wstring albumTitle;
    std::wstring albumArtist;
    uint32_t trackNumber = 0;
    uint32_t sampleRate = 0;
    uint16_t channelCount = 0;
    std::size_t frameCount = 0;
    double durationSeconds = 0.0;
};

struct AudioFileProbeOptions
{
    bool allowFrameCountingDecodeFallback = true;
    std::optional<std::size_t> maxFrameCount;
};

struct AudioFileData
{
    std::filesystem::path canonicalPath;
    std::string formatName;
    uint32_t sampleRate = 0;
    uint16_t channelCount = 0;
    std::size_t frameCount = 0;
    std::vector<float> interleavedSamples;
};

struct AudioFileLoadOptions
{
    std::optional<uint32_t> targetSampleRate;
    uint16_t maxChannels = 0;
    std::optional<std::size_t> maxFrameCount;
};

AudioFileProbe ProbeAudioFile(
    const std::filesystem::path& path,
    const AudioFileProbeOptions& options = {});
AudioFileData ReadAudioFile(
    const std::filesystem::path& path,
    const AudioFileLoadOptions& options = {});

} // namespace s2s::audio
