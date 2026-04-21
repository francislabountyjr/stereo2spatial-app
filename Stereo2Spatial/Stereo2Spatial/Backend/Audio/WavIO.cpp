#include "Backend/Audio/WavIO.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace s2s::audio
{
namespace
{

constexpr uint16_t kWaveFormatPcm = 0x0001;
constexpr uint16_t kWaveFormatIeeeFloat = 0x0003;
constexpr uint16_t kWaveFormatExtensible = 0xFFFE;

constexpr std::array<std::byte, 16> kSubFormatPcm = {
    std::byte{0x01}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00},
    std::byte{0x10}, std::byte{0x00},
    std::byte{0x80}, std::byte{0x00}, std::byte{0x00}, std::byte{0xAA},
    std::byte{0x00}, std::byte{0x38}, std::byte{0x9B}, std::byte{0x71}};

constexpr std::array<std::byte, 16> kSubFormatIeeeFloat = {
    std::byte{0x03}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00},
    std::byte{0x10}, std::byte{0x00},
    std::byte{0x80}, std::byte{0x00}, std::byte{0x00}, std::byte{0xAA},
    std::byte{0x00}, std::byte{0x38}, std::byte{0x9B}, std::byte{0x71}};

uint16_t ReadU16(const std::byte* bytes)
{
    return static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[0])) |
           (static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[1])) << 8);
}

uint32_t ReadU32(const std::byte* bytes)
{
    return static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[0])) |
           (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[1])) << 8) |
           (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[2])) << 16) |
           (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[3])) << 24);
}

int32_t ReadSigned24(const std::byte* bytes)
{
    const uint32_t packed =
        static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[0])) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[1])) << 8) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[2])) << 16);
    return (packed & 0x00800000u) != 0u
               ? static_cast<int32_t>(packed | 0xFF000000u)
               : static_cast<int32_t>(packed);
}

void WriteU16(std::ostream& stream, const uint16_t value)
{
    const std::array<char, 2> bytes = {
        static_cast<char>(value & 0xFFu),
        static_cast<char>((value >> 8) & 0xFFu),
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void WriteU32(std::ostream& stream, const uint32_t value)
{
    const std::array<char, 4> bytes = {
        static_cast<char>(value & 0xFFu),
        static_cast<char>((value >> 8) & 0xFFu),
        static_cast<char>((value >> 16) & 0xFFu),
        static_cast<char>((value >> 24) & 0xFFu),
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::vector<std::byte> ReadFileBytes(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open WAV file: " + path.string());
    }

    stream.seekg(0, std::ios::end);
    const std::streamoff fileSize = stream.tellg();
    stream.seekg(0, std::ios::beg);
    if (fileSize < 0)
    {
        throw std::runtime_error("Failed to determine WAV file size: " + path.string());
    }

    std::vector<std::byte> bytes(static_cast<std::size_t>(fileSize));
    if (!bytes.empty())
    {
        stream.read(reinterpret_cast<char*>(bytes.data()), fileSize);
    }
    if (!stream && !bytes.empty())
    {
        throw std::runtime_error("Failed to read WAV file: " + path.string());
    }
    return bytes;
}

void RequireChunkAvailable(
    const std::vector<std::byte>& bytes,
    const std::size_t offset,
    const std::size_t required,
    const std::string& context)
{
    if (offset > bytes.size() || required > bytes.size() - offset)
    {
        throw std::runtime_error("Malformed WAV file: truncated " + context);
    }
}

float SampleToFloat(
    const std::byte* sampleBytes,
    const uint16_t formatTag,
    const uint16_t bitsPerSample)
{
    if (formatTag == kWaveFormatIeeeFloat)
    {
        if (bitsPerSample == 32)
        {
            float value = 0.0f;
            std::memcpy(&value, sampleBytes, sizeof(float));
            return value;
        }
        if (bitsPerSample == 64)
        {
            double value = 0.0;
            std::memcpy(&value, sampleBytes, sizeof(double));
            return static_cast<float>(value);
        }
        throw std::runtime_error("Unsupported IEEE float WAV bit depth");
    }

    if (formatTag != kWaveFormatPcm)
    {
        throw std::runtime_error("Unsupported WAV format tag");
    }

    switch (bitsPerSample)
    {
    case 8:
        return (static_cast<float>(std::to_integer<uint8_t>(sampleBytes[0])) - 128.0f) / 128.0f;
    case 16:
        return static_cast<float>(static_cast<int16_t>(ReadU16(sampleBytes))) / 32768.0f;
    case 24:
        return static_cast<float>(ReadSigned24(sampleBytes)) / 8388608.0f;
    case 32:
    {
        const int32_t value = static_cast<int32_t>(ReadU32(sampleBytes));
        return static_cast<float>(value) / 2147483648.0f;
    }
    default:
        throw std::runtime_error("Unsupported PCM WAV bit depth");
    }
}

} // namespace

void WritePcm16WaveFile(
    const std::filesystem::path& path,
    const uint32_t sampleRate,
    const uint16_t channelCount,
    const uint32_t channelMask,
    const bool extensible,
    const std::vector<float>& interleavedSamples)
{
    if (sampleRate == 0)
    {
        throw std::runtime_error("WAV sample rate must be > 0");
    }
    if (channelCount == 0)
    {
        throw std::runtime_error("WAV channel count must be > 0");
    }
    if ((interleavedSamples.size() % channelCount) != 0u)
    {
        throw std::runtime_error("Interleaved sample count must be divisible by the channel count");
    }

    std::error_code error;
    const auto parent = path.parent_path();
    if (!parent.empty())
    {
        std::filesystem::create_directories(parent, error);
        if (error)
        {
            throw std::runtime_error("Failed to create WAV parent directory: " + parent.string());
        }
    }

    constexpr uint16_t bitsPerSample = 16;
    const uint16_t blockAlign = static_cast<uint16_t>(channelCount * (bitsPerSample / 8u));
    const uint32_t byteRate = sampleRate * blockAlign;
    const uint32_t dataChunkSize = static_cast<uint32_t>(interleavedSamples.size() * sizeof(int16_t));
    const uint32_t fmtChunkSize = extensible ? 40u : 16u;
    const uint32_t riffChunkSize = 4u + 8u + fmtChunkSize + 8u + dataChunkSize;

    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream)
    {
        throw std::runtime_error("Failed to open WAV file for writing: " + path.string());
    }

    stream.write("RIFF", 4);
    WriteU32(stream, riffChunkSize);
    stream.write("WAVE", 4);
    stream.write("fmt ", 4);
    WriteU32(stream, fmtChunkSize);
    if (extensible)
    {
        WriteU16(stream, kWaveFormatExtensible);
    }
    else
    {
        WriteU16(stream, kWaveFormatPcm);
    }
    WriteU16(stream, channelCount);
    WriteU32(stream, sampleRate);
    WriteU32(stream, byteRate);
    WriteU16(stream, blockAlign);
    WriteU16(stream, bitsPerSample);
    if (extensible)
    {
        WriteU16(stream, 22u);
        WriteU16(stream, bitsPerSample);
        WriteU32(stream, channelMask);
        stream.write(reinterpret_cast<const char*>(kSubFormatPcm.data()), static_cast<std::streamsize>(kSubFormatPcm.size()));
    }
    stream.write("data", 4);
    WriteU32(stream, dataChunkSize);

    for (const float sample : interleavedSamples)
    {
        const float clamped = std::clamp(sample, -1.0f, 1.0f);
        const int32_t scaled = static_cast<int32_t>(std::lrint(clamped * 32767.0f));
        const int16_t pcm = static_cast<int16_t>(std::clamp(
            scaled,
            static_cast<int32_t>(std::numeric_limits<int16_t>::min()),
            static_cast<int32_t>(std::numeric_limits<int16_t>::max())));
        WriteU16(stream, static_cast<uint16_t>(pcm));
    }

    if (!stream)
    {
        throw std::runtime_error("Failed while writing WAV file: " + path.string());
    }
}

WavData ReadWavFile(const std::filesystem::path& path)
{
    const std::vector<std::byte> bytes = ReadFileBytes(path);
    if (bytes.size() < 12)
    {
        throw std::runtime_error("WAV file is too small: " + path.string());
    }
    if (std::memcmp(bytes.data(), "RIFF", 4) != 0 || std::memcmp(bytes.data() + 8, "WAVE", 4) != 0)
    {
        throw std::runtime_error("File is not a RIFF/WAVE file: " + path.string());
    }

    uint16_t formatTag = 0;
    uint16_t channelCount = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    const std::byte* dataBytes = nullptr;
    std::size_t dataByteCount = 0;
    bool fmtSeen = false;

    for (std::size_t offset = 12; offset + 8 <= bytes.size();)
    {
        const std::byte* chunkHeader = bytes.data() + offset;
        const uint32_t declaredChunkSize = ReadU32(chunkHeader + 4);
        const std::size_t dataOffset = offset + 8;
        const bool isDataChunk = std::memcmp(chunkHeader, "data", 4) == 0;
        const bool openEndedDataChunk =
            isDataChunk && declaredChunkSize == std::numeric_limits<uint32_t>::max();
        const std::size_t chunkSize = openEndedDataChunk
                                          ? (bytes.size() - dataOffset)
                                          : static_cast<std::size_t>(declaredChunkSize);

        if (!openEndedDataChunk)
        {
            RequireChunkAvailable(bytes, dataOffset, chunkSize, "chunk");
        }

        if (std::memcmp(chunkHeader, "fmt ", 4) == 0)
        {
            if (chunkSize < 16)
            {
                throw std::runtime_error("Malformed WAV fmt chunk");
            }
            const std::byte* fmtBytes = bytes.data() + dataOffset;
            uint16_t rawFormatTag = ReadU16(fmtBytes + 0);
            channelCount = ReadU16(fmtBytes + 2);
            sampleRate = ReadU32(fmtBytes + 4);
            bitsPerSample = ReadU16(fmtBytes + 14);

            if (rawFormatTag == kWaveFormatExtensible)
            {
                if (chunkSize < 40)
                {
                    throw std::runtime_error("Malformed WAV extensible fmt chunk");
                }
                std::array<std::byte, 16> subFormat{};
                std::memcpy(subFormat.data(), fmtBytes + 24, subFormat.size());
                if (subFormat == kSubFormatPcm)
                {
                    formatTag = kWaveFormatPcm;
                }
                else if (subFormat == kSubFormatIeeeFloat)
                {
                    formatTag = kWaveFormatIeeeFloat;
                }
                else
                {
                    throw std::runtime_error("Unsupported WAV extensible sub-format");
                }
            }
            else
            {
                formatTag = rawFormatTag;
            }
            fmtSeen = true;
        }
        else if (isDataChunk)
        {
            dataBytes = bytes.data() + dataOffset;
            dataByteCount = chunkSize;
        }

        if (openEndedDataChunk)
        {
            break;
        }
        offset = dataOffset + chunkSize + (chunkSize % 2u);
    }

    if (!fmtSeen)
    {
        throw std::runtime_error("WAV file did not contain a fmt chunk");
    }
    if (dataBytes == nullptr || dataByteCount == 0)
    {
        throw std::runtime_error("WAV file did not contain any sample data");
    }
    if (channelCount == 0)
    {
        throw std::runtime_error("WAV file reported zero channels");
    }

    const std::size_t bytesPerSample = static_cast<std::size_t>(bitsPerSample / 8u);
    if (bytesPerSample == 0 || (dataByteCount % bytesPerSample) != 0u)
    {
        throw std::runtime_error("WAV file had an invalid sample size");
    }

    const std::size_t sampleCount = dataByteCount / bytesPerSample;
    if (sampleCount % channelCount != 0u)
    {
        throw std::runtime_error("WAV data size was not divisible by the channel count");
    }

    WavData result;
    result.sampleRate = sampleRate;
    result.channelCount = channelCount;
    result.frameCount = sampleCount / channelCount;
    result.interleavedSamples.resize(sampleCount);

    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        result.interleavedSamples[index] = SampleToFloat(
            dataBytes + index * bytesPerSample,
            formatTag,
            bitsPerSample);
    }
    return result;
}

void WriteWavFilePcm16(
    const std::filesystem::path& path,
    const uint32_t sampleRate,
    const uint16_t channelCount,
    const std::vector<float>& interleavedSamples)
{
    WritePcm16WaveFile(path, sampleRate, channelCount, 0u, false, interleavedSamples);
}

void WriteWavFilePcm16Extensible(
    const std::filesystem::path& path,
    const uint32_t sampleRate,
    const uint16_t channelCount,
    const uint32_t channelMask,
    const std::vector<float>& interleavedSamples)
{
    WritePcm16WaveFile(path, sampleRate, channelCount, channelMask, true, interleavedSamples);
}

} // namespace s2s::audio
