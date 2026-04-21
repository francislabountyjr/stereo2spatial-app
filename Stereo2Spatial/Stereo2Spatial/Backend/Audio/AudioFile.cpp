#include "Backend/Audio/AudioFile.h"

#include "Backend/Audio/WavIO.h"

#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfobjects.h>
#include <mfreadwrite.h>
#include <ShObjIdl_core.h>
#include <propkey.h>
#include <propvarutil.h>
#include <propsys.h>
#include <wrl/client.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cwctype>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif

#pragma comment(lib, "Propsys.lib")
#pragma comment(lib, "Shell32.lib")

namespace s2s::audio
{
namespace
{

using Microsoft::WRL::ComPtr;

class ScopedComApartment
{
  public:
    ScopedComApartment()
    {
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (hr == S_OK || hr == S_FALSE)
        {
            shouldUninitialize_ = true;
            return;
        }
        if (hr == RPC_E_CHANGED_MODE)
        {
            return;
        }
        throw std::runtime_error("CoInitializeEx failed with HRESULT " + FormatHr(hr));
    }

    ~ScopedComApartment()
    {
        if (shouldUninitialize_)
        {
            CoUninitialize();
        }
    }

  private:
    static std::string FormatHr(const HRESULT hr)
    {
        std::ostringstream stream;
        stream << "0x" << std::hex << std::uppercase << static_cast<unsigned long>(hr);
        return stream.str();
    }

    bool shouldUninitialize_ = false;
};

void EnsureMediaFoundationStarted()
{
    static std::once_flag flag;
    static HRESULT startupResult = S_OK;
    std::call_once(flag, []()
                   { startupResult = MFStartup(MF_VERSION, MFSTARTUP_FULL); });
    if (FAILED(startupResult))
    {
        std::ostringstream stream;
        stream << "MFStartup failed with HRESULT 0x"
               << std::hex
               << std::uppercase
               << static_cast<unsigned long>(startupResult);
        throw std::runtime_error(stream.str());
    }
}

std::string FormatHr(const HRESULT hr)
{
    std::ostringstream stream;
    stream << "0x" << std::hex << std::uppercase << static_cast<unsigned long>(hr);
    return stream.str();
}

std::wstring TrimWide(std::wstring value)
{
    auto const isSpace = [](wchar_t ch)
    {
        return std::iswspace(static_cast<wint_t>(ch)) != 0;
    };

    auto const begin = std::find_if_not(value.begin(), value.end(), isSpace);
    auto const end = std::find_if_not(value.rbegin(), value.rend(), isSpace).base();
    if (begin >= end)
    {
        return {};
    }

    return std::wstring(begin, end);
}

std::string LowercaseAscii(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](const unsigned char ch)
        {
            return static_cast<char>(std::tolower(ch));
        });
    return value;
}

std::string FormatNameForPath(const std::filesystem::path& path)
{
    std::string extension = LowercaseAscii(path.extension().string());
    if (!extension.empty() && extension.front() == '.')
    {
        extension.erase(extension.begin());
    }
    return extension.empty() ? std::string("audio") : extension;
}

std::wstring JoinWideValues(const std::vector<std::wstring>& values)
{
    std::wstring joined;
    for (size_t index = 0; index < values.size(); ++index)
    {
        if (index > 0)
        {
            joined += L", ";
        }

        joined += values[index];
    }

    return joined;
}

std::wstring ReadPropertyString(IPropertyStore* propertyStore, REFPROPERTYKEY key)
{
    if (propertyStore == nullptr)
    {
        return {};
    }

    PROPVARIANT value;
    PropVariantInit(&value);
    std::wstring result;
    if (SUCCEEDED(propertyStore->GetValue(key, &value)))
    {
        if (value.vt == (VT_VECTOR | VT_LPWSTR))
        {
            auto const* const entries = value.calpwstr.pElems;
            auto const count = value.calpwstr.cElems;
            if (entries != nullptr)
            {
                std::vector<std::wstring> parts;
                parts.reserve(count);
                for (ULONG index = 0; index < count; ++index)
                {
                    auto const entry = entries[index];
                    if (entry != nullptr)
                    {
                        const auto part = TrimWide(entry);
                        if (!part.empty())
                        {
                            parts.push_back(part);
                        }
                    }
                }

                result = JoinWideValues(parts);
            }
        }
        else
        {
            PWSTR text = nullptr;
            if (SUCCEEDED(PropVariantToStringAlloc(value, &text)) && text != nullptr)
            {
                result = TrimWide(text);
                CoTaskMemFree(text);
            }
        }
    }

    PropVariantClear(&value);
    return result;
}

uint32_t ReadPropertyUInt32(IPropertyStore* propertyStore, REFPROPERTYKEY key)
{
    if (propertyStore == nullptr)
    {
        return 0;
    }

    PROPVARIANT value;
    PropVariantInit(&value);
    uint32_t number = 0;
    if (SUCCEEDED(propertyStore->GetValue(key, &value)))
    {
        ULONG converted = 0;
        if (SUCCEEDED(PropVariantToUInt32(value, &converted)))
        {
            number = static_cast<uint32_t>(converted);
        }
    }

    PropVariantClear(&value);
    return number;
}

ComPtr<IPropertyStore> OpenPropertyStore(const std::filesystem::path& path)
{
    ComPtr<IPropertyStore> propertyStore;
    const auto hr = SHGetPropertyStoreFromParsingName(
        path.c_str(),
        nullptr,
        GPS_BESTEFFORT,
        IID_PPV_ARGS(&propertyStore));
    if (FAILED(hr))
    {
        return nullptr;
    }

    return propertyStore;
}

void PopulateProbeMetadata(const std::filesystem::path& canonicalPath, AudioFileProbe& probe)
{
    const auto propertyStore = OpenPropertyStore(canonicalPath);
    if (!propertyStore)
    {
        probe.title = canonicalPath.stem().wstring();
        return;
    }

    probe.title = ReadPropertyString(propertyStore.Get(), PKEY_Title);
    probe.artist = ReadPropertyString(propertyStore.Get(), PKEY_Music_Artist);
    probe.albumTitle = ReadPropertyString(propertyStore.Get(), PKEY_Music_AlbumTitle);
    probe.albumArtist = ReadPropertyString(propertyStore.Get(), PKEY_Music_AlbumArtist);
    probe.trackNumber = ReadPropertyUInt32(propertyStore.Get(), PKEY_Music_TrackNumber);
    if (probe.title.empty())
    {
        probe.title = canonicalPath.stem().wstring();
    }
}

bool PrefersNativeWavReader(const std::filesystem::path& path, const AudioFileLoadOptions& options)
{
    const std::string extension = LowercaseAscii(path.extension().string());
    return extension == ".wav" && !options.targetSampleRate.has_value();
}

ComPtr<IMFSourceReader> CreateSourceReader(const std::filesystem::path& path)
{
    EnsureMediaFoundationStarted();

    ComPtr<IMFSourceReader> reader;
    HRESULT hr = MFCreateSourceReaderFromURL(path.c_str(), nullptr, &reader);
    if (FAILED(hr))
    {
        throw std::runtime_error(
            "MFCreateSourceReaderFromURL failed for " + path.string() +
            " with HRESULT " + FormatHr(hr));
    }

    hr = reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to disable non-audio streams: " + FormatHr(hr));
    }
    hr = reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to select the first audio stream: " + FormatHr(hr));
    }

    return reader;
}

ComPtr<IMFMediaType> GetCurrentOrNativeAudioType(IMFSourceReader* reader)
{
    if (reader == nullptr)
    {
        throw std::runtime_error("Media Foundation source reader was null");
    }

    ComPtr<IMFMediaType> mediaType;
    HRESULT hr = reader->GetCurrentMediaType(
        static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
        &mediaType);
    if (SUCCEEDED(hr) && mediaType)
    {
        return mediaType;
    }

    hr = reader->GetNativeMediaType(
        static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
        0,
        &mediaType);
    if (FAILED(hr) || !mediaType)
    {
        throw std::runtime_error("Failed to query audio media type: " + FormatHr(hr));
    }
    return mediaType;
}

uint32_t RequiredUint32(IMFAttributes* attributes, const GUID& key, const char* description)
{
    UINT32 value = 0;
    const HRESULT hr = attributes->GetUINT32(key, &value);
    if (FAILED(hr))
    {
        throw std::runtime_error(
            std::string("Missing Media Foundation attribute for ") + description +
            ": " + FormatHr(hr));
    }
    return value;
}

AudioFileProbe BuildProbe(
    const std::filesystem::path& canonicalPath,
    IMFSourceReader* reader,
    IMFAttributes* mediaType)
{
    AudioFileProbe probe;
    probe.canonicalPath = canonicalPath;
    probe.formatName = FormatNameForPath(canonicalPath);
    probe.sampleRate = RequiredUint32(
        mediaType,
        MF_MT_AUDIO_SAMPLES_PER_SECOND,
        "sample rate");
    probe.channelCount = static_cast<uint16_t>(RequiredUint32(
        mediaType,
        MF_MT_AUDIO_NUM_CHANNELS,
        "channel count"));
    PopulateProbeMetadata(canonicalPath, probe);

    PROPVARIANT durationValue;
    PropVariantInit(&durationValue);
    const HRESULT durationHr = reader->GetPresentationAttribute(
        static_cast<DWORD>(MF_SOURCE_READER_MEDIASOURCE),
        MF_PD_DURATION,
        &durationValue);
    if (SUCCEEDED(durationHr) && durationValue.vt == VT_UI8)
    {
        constexpr double kHundredsOfNsPerSecond = 10000000.0;
        const double durationSeconds =
            static_cast<double>(durationValue.uhVal.QuadPart) / kHundredsOfNsPerSecond;
        probe.durationSeconds = durationSeconds;
        probe.frameCount = static_cast<std::size_t>(std::llround(
            durationSeconds * static_cast<double>(probe.sampleRate)));
    }
    PropVariantClear(&durationValue);
    return probe;
}

std::string FormatFrameLimit(std::size_t frameLimit, uint32_t sampleRate)
{
    std::ostringstream stream;
    stream << frameLimit << " frames";
    if (sampleRate > 0)
    {
        stream << " ("
               << std::fixed
               << std::setprecision(1)
               << (static_cast<double>(frameLimit) / static_cast<double>(sampleRate))
               << " seconds at "
               << sampleRate
               << " Hz)";
    }
    return stream.str();
}

void ThrowFrameLimitExceeded(
    const std::size_t actualFrameCount,
    const std::size_t frameLimit,
    const uint32_t sampleRate,
    const char* context)
{
    std::ostringstream stream;
    stream << context
           << " exceeded the supported decode limit of "
           << FormatFrameLimit(frameLimit, sampleRate)
           << ".";
    if (sampleRate > 0)
    {
        stream << " Encountered at least "
               << std::fixed
               << std::setprecision(1)
               << (static_cast<double>(actualFrameCount) / static_cast<double>(sampleRate))
               << " seconds.";
    }
    throw std::runtime_error(stream.str());
}

void EnsureFrameLimitWithinBudget(
    const std::size_t actualFrameCount,
    const std::optional<std::size_t>& maxFrameCount,
    const uint32_t sampleRate,
    const char* context)
{
    if (maxFrameCount.has_value() && actualFrameCount > *maxFrameCount)
    {
        ThrowFrameLimitExceeded(actualFrameCount, *maxFrameCount, sampleRate, context);
    }
}

std::size_t CountDecodedFrames(
    IMFSourceReader* reader,
    const uint16_t channelCount,
    const std::optional<std::size_t>& maxFrameCount = std::nullopt)
{
    if (reader == nullptr || channelCount == 0)
    {
        throw std::runtime_error("Invalid Media Foundation reader state for frame counting");
    }

    std::size_t frameCount = 0;
    while (true)
    {
        DWORD streamIndex = 0;
        DWORD flags = 0;
        LONGLONG timestamp = 0;
        ComPtr<IMFSample> sample;
        const HRESULT hr = reader->ReadSample(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
            0,
            &streamIndex,
            &flags,
            &timestamp,
            &sample);
        if (FAILED(hr))
        {
            throw std::runtime_error(
                "Media Foundation frame counting failed with HRESULT " + FormatHr(hr));
        }

        if (sample)
        {
            ComPtr<IMFMediaBuffer> buffer;
            const HRESULT bufferHr = sample->ConvertToContiguousBuffer(&buffer);
            if (FAILED(bufferHr))
            {
                throw std::runtime_error(
                    "Failed to flatten decoded audio sample while counting frames: " +
                    FormatHr(bufferHr));
            }

            BYTE* locked = nullptr;
            DWORD maxLength = 0;
            DWORD currentLength = 0;
            const HRESULT lockHr = buffer->Lock(&locked, &maxLength, &currentLength);
            if (FAILED(lockHr))
            {
                throw std::runtime_error(
                    "Failed to lock decoded audio buffer while counting frames: " +
                    FormatHr(lockHr));
            }

            const std::size_t floatCount =
                static_cast<std::size_t>(currentLength) / sizeof(float);
            frameCount += floatCount / channelCount;
            EnsureFrameLimitWithinBudget(
                frameCount,
                maxFrameCount,
                0,
                "Audio file");
            buffer->Unlock();
        }

        if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0)
        {
            break;
        }
    }
    return frameCount;
}

void ConfigureDecodedOutputType(
    IMFSourceReader* reader,
    const uint16_t channelCount,
    const uint32_t sampleRate)
{
    ComPtr<IMFMediaType> mediaType;
    HRESULT hr = MFCreateMediaType(&mediaType);
    if (FAILED(hr))
    {
        throw std::runtime_error("MFCreateMediaType failed with HRESULT " + FormatHr(hr));
    }

    hr = mediaType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set MF_MT_MAJOR_TYPE: " + FormatHr(hr));
    }
    hr = mediaType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set MFAudioFormat_Float: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channelCount);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set output channel count: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, sampleRate);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set output sample rate: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 32);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set output bit depth: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, channelCount * sizeof(float));
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set output block alignment: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(
        MF_MT_AUDIO_AVG_BYTES_PER_SECOND,
        sampleRate * channelCount * sizeof(float));
    if (FAILED(hr))
    {
        throw std::runtime_error(
            "Failed to set output average bytes per second: " + FormatHr(hr));
    }
    hr = mediaType->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to set MF_MT_ALL_SAMPLES_INDEPENDENT: " + FormatHr(hr));
    }

    hr = reader->SetCurrentMediaType(
        static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
        nullptr,
        mediaType.Get());
    if (FAILED(hr))
    {
        throw std::runtime_error(
            "Failed to configure decoded Media Foundation output type: " + FormatHr(hr));
    }
}

AudioFileData ReadViaMediaFoundation(
    const std::filesystem::path& canonicalPath,
    const AudioFileLoadOptions& options)
{
    ScopedComApartment apartment;
    ComPtr<IMFSourceReader> reader = CreateSourceReader(canonicalPath);
    const ComPtr<IMFMediaType> nativeType = GetCurrentOrNativeAudioType(reader.Get());
    const AudioFileProbe nativeProbe = BuildProbe(canonicalPath, reader.Get(), nativeType.Get());

    if (nativeProbe.channelCount == 0 || nativeProbe.sampleRate == 0)
    {
        throw std::runtime_error("Media Foundation returned an invalid audio format");
    }

    if (options.maxChannels > 0 && nativeProbe.channelCount > options.maxChannels)
    {
        throw std::runtime_error(
            "Audio file has " + std::to_string(nativeProbe.channelCount) +
            " channels but the current path accepts at most " +
            std::to_string(options.maxChannels));
    }

    const uint32_t targetSampleRate =
        options.targetSampleRate.value_or(nativeProbe.sampleRate);
    if (nativeProbe.durationSeconds > 0.0)
    {
        EnsureFrameLimitWithinBudget(
            static_cast<std::size_t>(std::llround(
                nativeProbe.durationSeconds * static_cast<double>(targetSampleRate))),
            options.maxFrameCount,
            targetSampleRate,
            "Audio file");
    }
    ConfigureDecodedOutputType(
        reader.Get(),
        nativeProbe.channelCount,
        targetSampleRate);

    const ComPtr<IMFMediaType> decodedType = GetCurrentOrNativeAudioType(reader.Get());
    const uint32_t decodedSampleRate = RequiredUint32(
        decodedType.Get(),
        MF_MT_AUDIO_SAMPLES_PER_SECOND,
        "decoded sample rate");
    const uint16_t decodedChannelCount = static_cast<uint16_t>(RequiredUint32(
        decodedType.Get(),
        MF_MT_AUDIO_NUM_CHANNELS,
        "decoded channel count"));

    AudioFileData audio;
    audio.canonicalPath = canonicalPath;
    audio.formatName = nativeProbe.formatName;
    audio.sampleRate = decodedSampleRate;
    audio.channelCount = decodedChannelCount;

    while (true)
    {
        DWORD streamIndex = 0;
        DWORD flags = 0;
        LONGLONG timestamp = 0;
        ComPtr<IMFSample> sample;
        const HRESULT hr = reader->ReadSample(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
            0,
            &streamIndex,
            &flags,
            &timestamp,
            &sample);
        if (FAILED(hr))
        {
            throw std::runtime_error("Media Foundation decode failed with HRESULT " + FormatHr(hr));
        }

        if (sample)
        {
            ComPtr<IMFMediaBuffer> buffer;
            const HRESULT bufferHr = sample->ConvertToContiguousBuffer(&buffer);
            if (FAILED(bufferHr))
            {
                throw std::runtime_error(
                    "Failed to flatten decoded audio sample: " + FormatHr(bufferHr));
            }

            BYTE* locked = nullptr;
            DWORD maxLength = 0;
            DWORD currentLength = 0;
            const HRESULT lockHr = buffer->Lock(&locked, &maxLength, &currentLength);
            if (FAILED(lockHr))
            {
                throw std::runtime_error(
                    "Failed to lock decoded audio buffer: " + FormatHr(lockHr));
            }

            const std::size_t floatCount =
                static_cast<std::size_t>(currentLength) / sizeof(float);
            const float* samples = reinterpret_cast<const float*>(locked);
            audio.interleavedSamples.insert(
                audio.interleavedSamples.end(),
                samples,
                samples + floatCount);
            if (audio.channelCount > 0)
            {
                EnsureFrameLimitWithinBudget(
                    audio.interleavedSamples.size() / audio.channelCount,
                    options.maxFrameCount,
                    audio.sampleRate,
                    "Audio file");
            }
            buffer->Unlock();
        }

        if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0)
        {
            break;
        }
    }

    if (audio.channelCount == 0)
    {
        throw std::runtime_error("Decoded audio did not expose a valid channel count");
    }
    audio.frameCount = audio.interleavedSamples.size() / audio.channelCount;
    return audio;
}

AudioFileData ReadViaNativeWavReader(
    const std::filesystem::path& canonicalPath,
    const AudioFileLoadOptions& options)
{
    const WavData wavData = ReadWavFile(canonicalPath);
    if (options.maxChannels > 0 && wavData.channelCount > options.maxChannels)
    {
        throw std::runtime_error(
            "Audio file has " + std::to_string(wavData.channelCount) +
            " channels but the current path accepts at most " +
            std::to_string(options.maxChannels));
    }

    AudioFileData audio;
    audio.canonicalPath = canonicalPath;
    audio.formatName = FormatNameForPath(canonicalPath);
    audio.sampleRate = wavData.sampleRate;
    audio.channelCount = wavData.channelCount;
    audio.frameCount = wavData.frameCount;
    EnsureFrameLimitWithinBudget(
        audio.frameCount,
        options.maxFrameCount,
        audio.sampleRate,
        "Audio file");
    audio.interleavedSamples = wavData.interleavedSamples;
    return audio;
}

} // namespace

AudioFileProbe ProbeAudioFile(
    const std::filesystem::path& path,
    const AudioFileProbeOptions& options)
{
    if (path.empty())
    {
        throw std::runtime_error("Audio file path must not be empty");
    }
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error("Audio file path does not exist: " + path.string());
    }

    ScopedComApartment apartment;
    const std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(path);
    ComPtr<IMFSourceReader> reader = CreateSourceReader(canonicalPath);
    const ComPtr<IMFMediaType> mediaType = GetCurrentOrNativeAudioType(reader.Get());
    AudioFileProbe probe = BuildProbe(canonicalPath, reader.Get(), mediaType.Get());
    if (probe.sampleRate == 0 || probe.channelCount == 0)
    {
        return probe;
    }
    if (probe.frameCount > 0 && probe.durationSeconds > 0.0)
    {
        EnsureFrameLimitWithinBudget(
            probe.frameCount,
            options.maxFrameCount,
            probe.sampleRate,
            "Audio file");
        return probe;
    }
    if (!options.allowFrameCountingDecodeFallback)
    {
        return probe;
    }

    ConfigureDecodedOutputType(reader.Get(), probe.channelCount, probe.sampleRate);
    probe.frameCount = CountDecodedFrames(
        reader.Get(),
        probe.channelCount,
        options.maxFrameCount);
    probe.durationSeconds =
        static_cast<double>(probe.frameCount) / static_cast<double>(probe.sampleRate);
    return probe;
}

AudioFileData ReadAudioFile(
    const std::filesystem::path& path,
    const AudioFileLoadOptions& options)
{
    if (path.empty())
    {
        throw std::runtime_error("Audio file path must not be empty");
    }
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error("Audio file path does not exist: " + path.string());
    }

    const std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(path);
    if (PrefersNativeWavReader(canonicalPath, options))
    {
        return ReadViaNativeWavReader(canonicalPath, options);
    }
    return ReadViaMediaFoundation(canonicalPath, options);
}

} // namespace s2s::audio
