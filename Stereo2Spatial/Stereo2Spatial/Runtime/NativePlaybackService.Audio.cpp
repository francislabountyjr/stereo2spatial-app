#include "pch.h"

#include "NativePlaybackService.Execution.h"

#include <stdexcept>

namespace Stereo2Spatial::NativePlaybackDetail
{
s2s::windows_audio::BedLayout LayoutForChannelCount(uint16_t const channelCount)
{
    switch (channelCount)
    {
    case 2:
        return s2s::windows_audio::BedLayout::kStereo;
    case 6:
        return s2s::windows_audio::BedLayout::k5_1;
    case 8:
        return s2s::windows_audio::BedLayout::k7_1;
    case 12:
        return s2s::windows_audio::BedLayout::k7_1_4;
    default:
        throw std::runtime_error(
            "Playback currently supports mono, stereo, 5.1, 7.1, or 7.1.4 content.");
    }
}

PreparedPlaybackAudio PreparePlaybackAudio(
    std::filesystem::path const& canonicalAudioPath,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate,
    uint16_t const maxChannels)
{
    auto decoded = Stereo2Spatial::ReadPlaybackAudioForNativePlayback(
        canonicalAudioPath,
        description,
        targetSampleRate,
        maxChannels);

    if (decoded.channelCount == 0 || decoded.frameCount == 0)
    {
        throw std::runtime_error(std::string(description) + " must contain at least one frame.");
    }

    if (decoded.channelCount == 1)
    {
        std::vector<float> stereoInterleaved;
        stereoInterleaved.reserve(decoded.frameCount * 2);
        for (std::size_t frameIndex = 0; frameIndex < decoded.frameCount; ++frameIndex)
        {
            auto const sample = decoded.interleavedSamples[frameIndex];
            stereoInterleaved.push_back(sample);
            stereoInterleaved.push_back(sample);
        }
        decoded.interleavedSamples = std::move(stereoInterleaved);
        decoded.channelCount = 2;
    }

    PreparedPlaybackAudio prepared;
    prepared.canonicalAudioPath = canonicalAudioPath;
    prepared.interleavedSamples = std::move(decoded.interleavedSamples);
    prepared.sampleRate = decoded.sampleRate;
    prepared.channelCount = decoded.channelCount;
    prepared.frameCount = decoded.frameCount;
    prepared.durationSeconds =
        decoded.sampleRate == 0
            ? 0.0
            : static_cast<double>(decoded.frameCount) / static_cast<double>(decoded.sampleRate);
    prepared.layout = LayoutForChannelCount(decoded.channelCount);
    return prepared;
}

PreparedPlaybackAudio PrepareStereoPlaybackAudio(
    std::filesystem::path const& path,
    char const* const description,
    std::optional<uint32_t> const targetSampleRate)
{
    auto decoded = Stereo2Spatial::ReadComparisonPlaybackAudioForNativePlayback(
        path,
        description,
        targetSampleRate);
    if (decoded.channelCount == 0 || decoded.frameCount == 0)
    {
        throw std::runtime_error(std::string(description) + " must contain at least one frame.");
    }

    if (decoded.channelCount == 1)
    {
        std::vector<float> stereoInterleaved;
        stereoInterleaved.reserve(decoded.frameCount * 2);
        for (std::size_t frameIndex = 0; frameIndex < decoded.frameCount; ++frameIndex)
        {
            auto const sample = decoded.interleavedSamples[frameIndex];
            stereoInterleaved.push_back(sample);
            stereoInterleaved.push_back(sample);
        }
        decoded.interleavedSamples = std::move(stereoInterleaved);
        decoded.channelCount = 2;
    }

    PreparedPlaybackAudio prepared;
    prepared.canonicalAudioPath = path;
    prepared.interleavedSamples = std::move(decoded.interleavedSamples);
    prepared.sampleRate = decoded.sampleRate;
    prepared.channelCount = decoded.channelCount;
    prepared.frameCount = decoded.frameCount;
    prepared.durationSeconds =
        decoded.sampleRate == 0
            ? 0.0
            : static_cast<double>(decoded.frameCount) / static_cast<double>(decoded.sampleRate);
    if (prepared.channelCount != 2)
    {
        throw std::runtime_error(std::string(description) + " must decode to mono or stereo audio.");
    }
    prepared.layout = s2s::windows_audio::BedLayout::kStereo;
    return prepared;
}

PreparedComparisonPlayback PrepareComparisonPlayback(
    ResolvedNativePlaybackRequest const& request)
{
    auto const binauralAudio = PrepareStereoPlaybackAudio(
        request.canonicalComparisonBinauralAudioPath,
        "Comparison binaural audio");
    auto const sourceAudio = PrepareStereoPlaybackAudio(
        request.canonicalComparisonSourceAudioPath,
        "Comparison source audio",
        binauralAudio.sampleRate);

    PreparedComparisonPlayback prepared;
    prepared.canonicalSourceAudioPath = sourceAudio.canonicalAudioPath;
    prepared.canonicalBinauralAudioPath = binauralAudio.canonicalAudioPath;
    prepared.sourceStereoInterleaved = sourceAudio.interleavedSamples;
    prepared.binauralStereoInterleaved = binauralAudio.interleavedSamples;
    prepared.sampleRate = binauralAudio.sampleRate;
    prepared.sourceFrameCount = sourceAudio.frameCount;
    prepared.binauralFrameCount = binauralAudio.frameCount;
    prepared.totalFrameCount = std::max(sourceAudio.frameCount, binauralAudio.frameCount);
    prepared.durationSeconds =
        prepared.sampleRate == 0
            ? 0.0
            : static_cast<double>(prepared.totalFrameCount) / static_cast<double>(prepared.sampleRate);
    return prepared;
}

std::vector<float> ProjectInterleavedChannels(
    std::vector<float> const& interleavedSamples,
    std::size_t const frameCount,
    std::vector<std::string> const& sourceChannelOrder,
    std::vector<std::string> const& targetChannelOrder)
{
    if (sourceChannelOrder.empty() || targetChannelOrder.empty())
    {
        throw std::runtime_error("Playback channel projection requires non-empty channel orders.");
    }

    if (interleavedSamples.size() != frameCount * sourceChannelOrder.size())
    {
        throw std::runtime_error("Playback channel projection received mismatched interleaved audio.");
    }

    if (sourceChannelOrder == targetChannelOrder)
    {
        return interleavedSamples;
    }

    std::unordered_map<std::string, std::size_t> sourceIndices;
    sourceIndices.reserve(sourceChannelOrder.size());
    for (std::size_t index = 0; index < sourceChannelOrder.size(); ++index)
    {
        sourceIndices.emplace(sourceChannelOrder[index], index);
    }

    std::vector<float> projected(frameCount * targetChannelOrder.size(), 0.0f);
    for (std::size_t frameIndex = 0; frameIndex < frameCount; ++frameIndex)
    {
        auto const sourceFrameOffset = frameIndex * sourceChannelOrder.size();
        auto const targetFrameOffset = frameIndex * targetChannelOrder.size();

        for (std::size_t targetIndex = 0; targetIndex < targetChannelOrder.size(); ++targetIndex)
        {
            auto const sourceIterator = sourceIndices.find(targetChannelOrder[targetIndex]);
            if (sourceIterator == sourceIndices.end())
            {
                continue;
            }

            projected[targetFrameOffset + targetIndex] =
                interleavedSamples[sourceFrameOffset + sourceIterator->second];
        }
    }

    return projected;
}

std::vector<float> MakePlanarAudio(
    std::vector<float> const& interleavedSamples,
    std::size_t const frameCount,
    std::size_t const channelCount)
{
    if (interleavedSamples.size() != frameCount * channelCount)
    {
        throw std::runtime_error("Playback planar conversion received mismatched interleaved audio.");
    }

    std::vector<float> planar(frameCount * channelCount, 0.0f);
    for (std::size_t frameIndex = 0; frameIndex < frameCount; ++frameIndex)
    {
        for (std::size_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
        {
            planar[channelIndex * frameCount + frameIndex] =
                interleavedSamples[frameIndex * channelCount + channelIndex];
        }
    }
    return planar;
}

float StereoSampleAt(
    std::vector<float> const& stereoInterleaved,
    std::size_t const frameCount,
    std::size_t const frameIndex,
    std::size_t const channelIndex)
{
    if (frameIndex >= frameCount)
    {
        return 0.0f;
    }

    auto const sampleIndex = frameIndex * 2 + channelIndex;
    return sampleIndex < stereoInterleaved.size() ? stereoInterleaved[sampleIndex] : 0.0f;
}

void BuildComparisonChunk(
    PreparedComparisonPlayback const& comparison,
    ComparisonRoute const route,
    std::size_t const frameOffset,
    uint32_t const frameCount,
    std::vector<float>& leftChannel,
    std::vector<float>& rightChannel)
{
    leftChannel.assign(frameCount, 0.0f);
    rightChannel.assign(frameCount, 0.0f);

    for (uint32_t chunkFrame = 0; chunkFrame < frameCount; ++chunkFrame)
    {
        auto const absoluteFrame = frameOffset + chunkFrame;
        if (route == ComparisonRoute::SourceLeftBinauralRight)
        {
            leftChannel[chunkFrame] = StereoSampleAt(
                comparison.sourceStereoInterleaved,
                comparison.sourceFrameCount,
                absoluteFrame,
                0);
            rightChannel[chunkFrame] = StereoSampleAt(
                comparison.binauralStereoInterleaved,
                comparison.binauralFrameCount,
                absoluteFrame,
                1);
        }
        else
        {
            leftChannel[chunkFrame] = StereoSampleAt(
                comparison.binauralStereoInterleaved,
                comparison.binauralFrameCount,
                absoluteFrame,
                0);
            rightChannel[chunkFrame] = StereoSampleAt(
                comparison.sourceStereoInterleaved,
                comparison.sourceFrameCount,
                absoluteFrame,
                1);
        }
    }
}
} // namespace Stereo2Spatial::NativePlaybackDetail
