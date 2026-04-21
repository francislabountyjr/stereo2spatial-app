#include "pch.h"

#include "NativePlaybackAudioPreparation.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
constexpr uint64_t kMaxPlaybackArtifactDecodedBytes = 1024ull * 1024ull * 1024ull;
constexpr uint64_t kMaxPlaybackComparisonInputDecodedBytes = 512ull * 1024ull * 1024ull;

uint16_t EffectivePlaybackChannelCount(uint16_t channelCount) noexcept
{
    return channelCount == 1 ? static_cast<uint16_t>(2) : channelCount;
}

std::size_t FrameBudgetForDecodedBytes(
    uint64_t const decodedByteBudget,
    uint16_t const channelCount)
{
    if (channelCount == 0)
    {
        throw std::runtime_error("Playback decode budget requires a non-zero channel count.");
    }

    auto const bytesPerFrame =
        static_cast<uint64_t>(channelCount) * sizeof(float);
    auto const frameBudget = decodedByteBudget / bytesPerFrame;
    if (frameBudget == 0)
    {
        throw std::runtime_error("Playback decode budget was smaller than a single audio frame.");
    }

    return static_cast<std::size_t>(frameBudget);
}

bool IsDecodeBudgetError(std::string_view const message) noexcept
{
    return message.find("supported decode limit") != std::string_view::npos;
}

std::string RewriteDecodeBudgetError(
    char const* const description,
    std::string_view const message)
{
    constexpr std::string_view kAudioFilePrefix = "Audio file";
    if (message.rfind(kAudioFilePrefix, 0) == 0)
    {
        return std::string(description) + std::string(message.substr(kAudioFilePrefix.size()));
    }

    return std::string(description) + ": " + std::string(message);
}

s2s::audio::AudioFileLoadOptions BuildPlaybackAudioLoadOptions(
    std::filesystem::path const& canonicalAudioPath,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate,
    uint16_t const maxChannels,
    uint64_t const decodedByteBudget)
{
    auto const probe = s2s::audio::ProbeAudioFile(
        canonicalAudioPath,
        {
            .allowFrameCountingDecodeFallback = false,
        });
    if (probe.channelCount == 0 || probe.sampleRate == 0)
    {
        throw std::runtime_error(std::string(description) + " did not expose a valid decoded audio format.");
    }

    if (maxChannels > 0 && probe.channelCount > maxChannels)
    {
        throw std::runtime_error(
            std::string(description) +
            " has " + std::to_string(probe.channelCount) +
            " channels but the native playback path accepts at most " +
            std::to_string(maxChannels) + ".");
    }

    return s2s::audio::AudioFileLoadOptions{
        .targetSampleRate = targetSampleRate,
        .maxChannels = maxChannels,
        .maxFrameCount = FrameBudgetForDecodedBytes(
            decodedByteBudget,
            EffectivePlaybackChannelCount(probe.channelCount)),
    };
}

s2s::audio::AudioFileData ReadPlaybackAudioWithBudget(
    std::filesystem::path const& canonicalAudioPath,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate,
    uint16_t const maxChannels,
    uint64_t const decodedByteBudget)
{
    auto const loadOptions = BuildPlaybackAudioLoadOptions(
        canonicalAudioPath,
        description,
        targetSampleRate,
        maxChannels,
        decodedByteBudget);
    try
    {
        return s2s::audio::ReadAudioFile(canonicalAudioPath, loadOptions);
    }
    catch (std::runtime_error const& error)
    {
        if (!IsDecodeBudgetError(error.what()))
        {
            throw;
        }

        throw std::runtime_error(
            RewriteDecodeBudgetError(description, error.what()));
    }
}
} // namespace

namespace Stereo2Spatial
{
s2s::audio::AudioFileData ReadPlaybackAudioForNativePlayback(
    std::filesystem::path const& canonicalAudioPath,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate,
    uint16_t const maxChannels)
{
    return ReadPlaybackAudioWithBudget(
        canonicalAudioPath,
        description,
        targetSampleRate,
        maxChannels,
        kMaxPlaybackArtifactDecodedBytes);
}

s2s::audio::AudioFileData ReadComparisonPlaybackAudioForNativePlayback(
    std::filesystem::path const& canonicalAudioPath,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate)
{
    return ReadPlaybackAudioWithBudget(
        canonicalAudioPath,
        description,
        targetSampleRate,
        2,
        kMaxPlaybackComparisonInputDecodedBytes);
}
} // namespace Stereo2Spatial
