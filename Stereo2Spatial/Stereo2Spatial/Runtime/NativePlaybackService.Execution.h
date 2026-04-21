#pragma once

#include "NativePlaybackService.Shared.h"
#include "NativePlaybackAudioPreparation.h"
#include "NativePlaybackRequestContract.h"

#include <optional>
#include <string_view>
#include <unordered_map>

#include "Backend/Audio/AudioFile.h"
#include "Backend/Platform/Windows/SpatialAudio.h"
#include "Backend/Platform/Windows/WasapiAudio.h"

namespace Stereo2Spatial::NativePlaybackDetail
{
using Stereo2Spatial::NativePlaybackSessionKind;
using Stereo2Spatial::ResolvedNativePlaybackRequest;

inline constexpr std::string_view kSpatialFramesPerBufferExceededError =
    "Requested render frame count exceeded framesPerBuffer.";

struct PreparedPlaybackAudio
{
    std::filesystem::path canonicalAudioPath;
    std::vector<float> interleavedSamples;
    uint32_t sampleRate = 0;
    uint16_t channelCount = 0;
    std::size_t frameCount = 0;
    double durationSeconds = 0.0;
    s2s::windows_audio::BedLayout layout = s2s::windows_audio::BedLayout::kStereo;
};

struct PreparedComparisonPlayback
{
    std::filesystem::path canonicalSourceAudioPath;
    std::filesystem::path canonicalBinauralAudioPath;
    std::vector<float> sourceStereoInterleaved;
    std::vector<float> binauralStereoInterleaved;
    uint32_t sampleRate = 0;
    std::size_t sourceFrameCount = 0;
    std::size_t binauralFrameCount = 0;
    std::size_t totalFrameCount = 0;
    double durationSeconds = 0.0;
};

s2s::windows_audio::BedLayout LayoutForChannelCount(uint16_t channelCount);
PreparedPlaybackAudio PreparePlaybackAudio(
    std::filesystem::path const& canonicalAudioPath,
    char const* description,
    std::optional<uint32_t> targetSampleRate = std::nullopt,
    uint16_t maxChannels = 0);
PreparedPlaybackAudio PrepareStereoPlaybackAudio(
    std::filesystem::path const& path,
    char const* description,
    std::optional<uint32_t> targetSampleRate = std::nullopt);
PreparedComparisonPlayback PrepareComparisonPlayback(
    ResolvedNativePlaybackRequest const& request);
std::vector<float> ProjectInterleavedChannels(
    std::vector<float> const& interleavedSamples,
    std::size_t frameCount,
    std::vector<std::string> const& sourceChannelOrder,
    std::vector<std::string> const& targetChannelOrder);
std::vector<float> MakePlanarAudio(
    std::vector<float> const& interleavedSamples,
    std::size_t frameCount,
    std::size_t channelCount);
float StereoSampleAt(
    std::vector<float> const& stereoInterleaved,
    std::size_t frameCount,
    std::size_t frameIndex,
    std::size_t channelIndex);
void BuildComparisonChunk(
    PreparedComparisonPlayback const& comparison,
    ComparisonRoute route,
    std::size_t frameOffset,
    uint32_t frameCount,
    std::vector<float>& leftChannel,
    std::vector<float>& rightChannel);
bool TryAdjustSpatialQuantum(
    s2s::windows_audio::SpatialBedStream const& stream,
    std::string const& errorMessage,
    uint32_t& quantumFrames);
bool RenderPreparedPlaybackAudio(
    PreparedPlaybackAudio const& audio,
    int64_t startFrame,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    std::string const& preferredBackend,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackResult& result,
    std::string& errorMessage);
bool RenderPreparedComparisonPlayback(
    PreparedComparisonPlayback const& comparison,
    int64_t startFrame,
    std::string const& defaultRouteId,
    std::string const& sessionKind,
    std::string const& preferredBackend,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    NativePlaybackResult& result,
    std::string& errorMessage);
} // namespace Stereo2Spatial::NativePlaybackDetail
