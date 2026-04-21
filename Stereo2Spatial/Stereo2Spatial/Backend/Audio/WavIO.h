#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace s2s::audio
{

struct WavData
{
    uint32_t sampleRate = 0;
    uint16_t channelCount = 0;
    std::size_t frameCount = 0;
    std::vector<float> interleavedSamples;
};

WavData ReadWavFile(const std::filesystem::path& path);
void WriteWavFilePcm16(
    const std::filesystem::path& path,
    uint32_t sampleRate,
    uint16_t channelCount,
    const std::vector<float>& interleavedSamples);
void WriteWavFilePcm16Extensible(
    const std::filesystem::path& path,
    uint32_t sampleRate,
    uint16_t channelCount,
    uint32_t channelMask,
    const std::vector<float>& interleavedSamples);

} // namespace s2s::audio
