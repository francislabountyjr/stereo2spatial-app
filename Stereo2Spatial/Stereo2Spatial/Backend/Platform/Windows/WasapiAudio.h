#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <audioclient.h>

#include "Backend/Platform/Windows/SpatialAudio.h"

namespace s2s::windows_audio
{

struct SharedModeFormatInfo
{
    uint16_t formatTag = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    uint16_t validBitsPerSample = 0;
    uint16_t blockAlign = 0;
    uint32_t avgBytesPerSec = 0;
    uint16_t cbSize = 0;
    uint32_t channelMask = 0;
    std::string sampleType;
};

struct SharedModePeriodInfo
{
    uint32_t defaultPeriodFrames = 0;
    uint32_t fundamentalPeriodFrames = 0;
    uint32_t minPeriodFrames = 0;
    uint32_t maxPeriodFrames = 0;
};

struct SharedModeProbeResult
{
    bool endpointResolved = false;
    bool audioClientAvailable = false;
    bool audioClient3Available = false;
    bool exactFormatSupported = false;
    bool chosenFormatSupported = false;
    std::string error;
    std::string endpointId;
    std::string endpointName;
    SharedModeFormatInfo requestedFormat;
    SharedModeFormatInfo closestMatchFormat;
    SharedModeFormatInfo mixFormat;
    SharedModeFormatInfo chosenFormat;
    std::string chosenFormatSource;
    SharedModePeriodInfo periodInfo;
};

struct SharedModeSelectionResult
{
    bool found = false;
    BedLayout selectedLayout = BedLayout::k7_1_4;
    SharedModeProbeResult probe;
};

class WasapiSharedStream
{
  public:
    WasapiSharedStream();
    ~WasapiSharedStream();

    WasapiSharedStream(const WasapiSharedStream&) = delete;
    WasapiSharedStream& operator=(const WasapiSharedStream&) = delete;

    bool Open(BedLayout layout, uint32_t sampleRate, std::string& errorMessage);
    bool RenderInterleaved(
        const float* interleavedFrames,
        uint32_t frameCount,
        std::string& errorMessage);
    void Close();

    bool IsOpen() const;
    BedLayout Layout() const;
    int ChannelCount() const;
    uint32_t SampleRate() const;
    uint32_t BufferFrameCount() const;
    const SharedModeFormatInfo& FormatInfo() const;
    std::string EndpointId() const;
    std::string EndpointName() const;

  private:
    struct Impl;
    Impl* impl_ = nullptr;
};

uint32_t WaveExtensibleChannelMask(BedLayout layout);
std::vector<std::string> WaveExtensibleChannelNamesForLayout(BedLayout layout);
SharedModeProbeResult ProbeDefaultSharedEndpoint(BedLayout layout, uint32_t sampleRate);
SharedModeSelectionResult SelectBestSharedEndpoint(BedLayout preferredLayout, uint32_t sampleRate);

} // namespace s2s::windows_audio
