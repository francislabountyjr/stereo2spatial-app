#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <audioclient.h>

namespace s2s::windows_audio
{

enum class BedLayout
{
    kStereo,
    k5_1,
    k7_1,
    k7_1_4,
};

struct ObjectFormatInfo
{
    uint16_t formatTag = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    uint16_t blockAlign = 0;
    uint32_t avgBytesPerSec = 0;
    uint16_t cbSize = 0;
    std::string sampleType;
};

struct LayoutProbeInfo
{
    std::string id;
    uint32_t requestedMask = 0;
    bool nativeSupported = false;
    std::vector<std::string> channelNames;
};

struct ProbeResult
{
    bool endpointResolved = false;
    bool spatialClientAvailable = false;
    bool preferredStreamPreflightAvailable = false;
    bool monoFloat48kSupported = false;
    bool offloadCapable = false;
    std::string error;
    std::string endpointId;
    std::string endpointName;
    uint32_t nativeStaticObjectMask = 0;
    uint32_t maxDynamicObjectCount = 0;
    uint32_t preferredMaxFrameCount = 0;
    uint32_t offloadMaxFrameCount = 0;
    std::string preferredFormatSource;
    ObjectFormatInfo preferredObjectFormat;
    std::vector<ObjectFormatInfo> supportedObjectFormats;
    std::vector<LayoutProbeInfo> layouts;
};

struct OpenStreamConfig
{
    BedLayout layout = BedLayout::k7_1_4;
    AUDIO_STREAM_CATEGORY category = AudioCategory_Movie;
};

class SpatialBedStream
{
  public:
    SpatialBedStream();
    ~SpatialBedStream();

    SpatialBedStream(const SpatialBedStream&) = delete;
    SpatialBedStream& operator=(const SpatialBedStream&) = delete;

    bool Open(const OpenStreamConfig& config, std::string& errorMessage);
    bool RenderPass(
        const std::vector<const float*>& channelPlanes,
        uint32_t frameCount,
        bool endOfStream,
        std::string& errorMessage);
    void Close();

    bool IsOpen() const;
    BedLayout Layout() const;
    uint32_t FramesPerBuffer() const;
    const ObjectFormatInfo& ObjectFormatInfo() const;
    int ChannelCount() const;
    std::string EndpointId() const;
    std::string EndpointName() const;

  private:
    struct Impl;
    Impl* impl_ = nullptr;
};

std::string ToString(BedLayout layout);
bool TryParseBedLayout(const std::string& value, BedLayout& layout);
std::vector<std::string> ChannelNamesForLayout(BedLayout layout);
ProbeResult ProbeDefaultEndpoint(BedLayout preferredLayout, AUDIO_STREAM_CATEGORY category);

} // namespace s2s::windows_audio
