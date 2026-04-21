#include "Backend/Platform/Windows/WasapiAudio.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmdeviceapi.h>
#include <propidl.h>
#include <functiondiscoverykeys_devpkey.h>
#include <ksmedia.h>
#include <audioclient.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>

#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif

namespace s2s::windows_audio
{
namespace
{

using Microsoft::WRL::ComPtr;

constexpr DWORD kRenderWaitTimeoutMs = 1000;

enum class SampleFormatKind
{
    kUnknown,
    kFloat32,
    kPcm16,
};

struct ScopedComApartment
{
    ScopedComApartment()
        : status(CoInitializeEx(nullptr, COINIT_MULTITHREADED)), uninitialize(SUCCEEDED(status) || status == S_FALSE)
    {
    }

    ~ScopedComApartment()
    {
        if (uninitialize)
        {
            CoUninitialize();
        }
    }

    HRESULT status = E_FAIL;
    bool uninitialize = false;
};

struct ScopedHandle
{
    ScopedHandle() = default;
    explicit ScopedHandle(HANDLE handleIn)
        : handle(handleIn)
    {
    }

    ~ScopedHandle()
    {
        Reset();
    }

    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    void Reset(HANDLE newHandle = nullptr)
    {
        if (handle != nullptr)
        {
            CloseHandle(handle);
        }
        handle = newHandle;
    }

    HANDLE Get() const
    {
        return handle;
    }

    bool Valid() const
    {
        return handle != nullptr;
    }

    HANDLE handle = nullptr;
};

struct ClientContext
{
    ComPtr<IMMDevice> endpoint;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioClient3> client3;
    std::string endpointId;
    std::string endpointName;
};

std::string WideToUtf8(const wchar_t* value)
{
    if (value == nullptr || value[0] == L'\0')
    {
        return {};
    }

    const int required = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (required <= 1)
    {
        return {};
    }

    std::string result(static_cast<std::size_t>(required - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value, -1, result.data(), required, nullptr, nullptr);
    return result;
}

std::string HrToString(const HRESULT hr)
{
    char buffer[32] = {};
    std::snprintf(buffer, sizeof(buffer), "0x%08X", static_cast<unsigned int>(hr));
    return std::string(buffer);
}

std::string DescribeHr(const HRESULT hr)
{
    switch (hr)
    {
    case AUDCLNT_E_UNSUPPORTED_FORMAT:
        return "AUDCLNT_E_UNSUPPORTED_FORMAT";
    case AUDCLNT_E_DEVICE_INVALIDATED:
        return "AUDCLNT_E_DEVICE_INVALIDATED";
    case AUDCLNT_E_ENDPOINT_CREATE_FAILED:
        return "AUDCLNT_E_ENDPOINT_CREATE_FAILED";
    case AUDCLNT_E_RESOURCES_INVALIDATED:
        return "AUDCLNT_E_RESOURCES_INVALIDATED";
    case AUDCLNT_E_SERVICE_NOT_RUNNING:
        return "AUDCLNT_E_SERVICE_NOT_RUNNING";
    case AUDCLNT_E_BUFFER_TOO_LARGE:
        return "AUDCLNT_E_BUFFER_TOO_LARGE";
    case AUDCLNT_E_OUT_OF_ORDER:
        return "AUDCLNT_E_OUT_OF_ORDER";
    case E_NOINTERFACE:
        return "E_NOINTERFACE";
    case E_ACCESSDENIED:
        return "E_ACCESSDENIED";
    case E_INVALIDARG:
        return "E_INVALIDARG";
    default:
        return HrToString(hr);
    }
}

bool LoadEndpointName(IMMDevice* endpoint, std::string& endpointName)
{
    ComPtr<IPropertyStore> propertyStore;
    if (FAILED(endpoint->OpenPropertyStore(STGM_READ, &propertyStore)))
    {
        return false;
    }

    PROPVARIANT value;
    PropVariantInit(&value);
    const HRESULT hr = propertyStore->GetValue(PKEY_Device_FriendlyName, &value);
    if (SUCCEEDED(hr) && value.vt == VT_LPWSTR)
    {
        endpointName = WideToUtf8(value.pwszVal);
    }
    PropVariantClear(&value);
    return SUCCEEDED(hr);
}

bool OpenDefaultAudioClient(ClientContext& context, std::string& errorMessage)
{
    ComPtr<IMMDeviceEnumerator> deviceEnumerator;
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&deviceEnumerator));
    if (FAILED(hr))
    {
        errorMessage = "CoCreateInstance(MMDeviceEnumerator) failed: " + DescribeHr(hr);
        return false;
    }

    hr = deviceEnumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &context.endpoint);
    if (FAILED(hr))
    {
        errorMessage = "GetDefaultAudioEndpoint failed: " + DescribeHr(hr);
        return false;
    }

    LPWSTR endpointId = nullptr;
    hr = context.endpoint->GetId(&endpointId);
    if (SUCCEEDED(hr) && endpointId != nullptr)
    {
        context.endpointId = WideToUtf8(endpointId);
        CoTaskMemFree(endpointId);
    }
    LoadEndpointName(context.endpoint.Get(), context.endpointName);

    hr = context.endpoint->Activate(
        __uuidof(IAudioClient3),
        CLSCTX_INPROC_SERVER,
        nullptr,
        reinterpret_cast<void**>(context.client3.GetAddressOf()));
    if (SUCCEEDED(hr))
    {
        context.client3.As(&context.client);
        return true;
    }

    hr = context.endpoint->Activate(
        __uuidof(IAudioClient),
        CLSCTX_INPROC_SERVER,
        nullptr,
        reinterpret_cast<void**>(context.client.GetAddressOf()));
    if (FAILED(hr))
    {
        errorMessage = "IMMDevice::Activate(IAudioClient) failed: " + DescribeHr(hr);
        return false;
    }
    return true;
}

std::vector<std::byte> CopyWaveFormat(const WAVEFORMATEX& format)
{
    const std::size_t size = sizeof(WAVEFORMATEX) + format.cbSize;
    std::vector<std::byte> storage(size);
    std::memcpy(storage.data(), &format, size);
    return storage;
}

const WAVEFORMATEX* WaveFormatFromStorage(const std::vector<std::byte>& storage)
{
    return reinterpret_cast<const WAVEFORMATEX*>(storage.data());
}

uint32_t ChannelMaskFromWaveFormat(const WAVEFORMATEX& format)
{
    if (format.wFormatTag == WAVE_FORMAT_EXTENSIBLE && format.cbSize >= 22)
    {
        const auto& extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(format);
        return extensible.dwChannelMask;
    }
    return 0;
}

SampleFormatKind ClassifyFormat(const WAVEFORMATEX& format)
{
    if (format.wFormatTag == WAVE_FORMAT_IEEE_FLOAT && format.wBitsPerSample == 32)
    {
        return SampleFormatKind::kFloat32;
    }
    if (format.wFormatTag == WAVE_FORMAT_PCM && format.wBitsPerSample == 16)
    {
        return SampleFormatKind::kPcm16;
    }
    if (format.wFormatTag == WAVE_FORMAT_EXTENSIBLE && format.cbSize >= 22)
    {
        const auto& extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(format);
        if (
            extensible.SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT &&
            extensible.Format.wBitsPerSample == 32)
        {
            return SampleFormatKind::kFloat32;
        }
        if (
            extensible.SubFormat == KSDATAFORMAT_SUBTYPE_PCM &&
            extensible.Format.wBitsPerSample == 16)
        {
            return SampleFormatKind::kPcm16;
        }
    }
    return SampleFormatKind::kUnknown;
}

SharedModeFormatInfo FormatInfoFromWaveFormat(const WAVEFORMATEX& format)
{
    SharedModeFormatInfo info;
    info.formatTag = format.wFormatTag;
    info.channels = format.nChannels;
    info.sampleRate = format.nSamplesPerSec;
    info.bitsPerSample = format.wBitsPerSample;
    info.blockAlign = format.nBlockAlign;
    info.avgBytesPerSec = format.nAvgBytesPerSec;
    info.cbSize = format.cbSize;
    info.channelMask = ChannelMaskFromWaveFormat(format);

    if (format.wFormatTag == WAVE_FORMAT_EXTENSIBLE && format.cbSize >= 22)
    {
        const auto& extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(format);
        info.validBitsPerSample = extensible.Samples.wValidBitsPerSample;
    }
    else
    {
        info.validBitsPerSample = format.wBitsPerSample;
    }

    switch (ClassifyFormat(format))
    {
    case SampleFormatKind::kFloat32:
        info.sampleType = "float32";
        break;
    case SampleFormatKind::kPcm16:
        info.sampleType = "pcm16";
        break;
    default:
        info.sampleType = "unsupported";
        break;
    }
    return info;
}

int ChannelCountForLayout(const BedLayout layout)
{
    switch (layout)
    {
    case BedLayout::kStereo:
        return 2;
    case BedLayout::k5_1:
        return 6;
    case BedLayout::k7_1:
        return 8;
    case BedLayout::k7_1_4:
        return 12;
    }
    return 12;
}

std::vector<BedLayout> FallbackLayouts(const BedLayout preferredLayout)
{
    switch (preferredLayout)
    {
    case BedLayout::kStereo:
        return {BedLayout::kStereo};
    case BedLayout::k5_1:
        return {BedLayout::k5_1};
    case BedLayout::k7_1:
        return {BedLayout::k7_1, BedLayout::k5_1};
    case BedLayout::k7_1_4:
        return {BedLayout::k7_1_4, BedLayout::k7_1, BedLayout::k5_1};
    }
    return {BedLayout::k7_1_4, BedLayout::k7_1, BedLayout::k5_1};
}

bool IsCompatibleClosestMatch(
    const WAVEFORMATEX& format,
    const BedLayout layout,
    const uint32_t sampleRate)
{
    if (ClassifyFormat(format) == SampleFormatKind::kUnknown)
    {
        return false;
    }
    if (format.nChannels != ChannelCountForLayout(layout))
    {
        return false;
    }
    if (format.nSamplesPerSec != sampleRate)
    {
        return false;
    }
    const uint32_t requestedMask = WaveExtensibleChannelMask(layout);
    const uint32_t actualMask = ChannelMaskFromWaveFormat(format);
    if (actualMask == requestedMask)
    {
        return true;
    }

    // Some shared-mode stereo endpoints report WAVEFORMATEX and omit dwChannelMask, so
    // treat maskless stereo as equivalent to the requested stereo layout.
    if (layout == BedLayout::kStereo && actualMask == 0)
    {
        return true;
    }

    return false;
}

std::vector<std::byte> BuildRequestedFormat(const BedLayout layout, const uint32_t sampleRate)
{
    WAVEFORMATEXTENSIBLE format = {};
    format.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    format.Format.nChannels = static_cast<WORD>(ChannelCountForLayout(layout));
    format.Format.nSamplesPerSec = sampleRate;
    format.Format.wBitsPerSample = 32;
    format.Format.nBlockAlign =
        static_cast<WORD>(format.Format.nChannels * (format.Format.wBitsPerSample / 8));
    format.Format.nAvgBytesPerSec = format.Format.nSamplesPerSec * format.Format.nBlockAlign;
    format.Format.cbSize = 22;
    format.Samples.wValidBitsPerSample = format.Format.wBitsPerSample;
    format.dwChannelMask = WaveExtensibleChannelMask(layout);
    format.SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
    return CopyWaveFormat(reinterpret_cast<const WAVEFORMATEX&>(format));
}

bool ChooseSharedModeFormat(
    IAudioClient* client,
    const BedLayout layout,
    const uint32_t sampleRate,
    SharedModeProbeResult& result,
    std::vector<std::byte>& chosenFormatStorage,
    std::string& errorMessage)
{
    std::vector<std::byte> requestedFormatStorage = BuildRequestedFormat(layout, sampleRate);
    const WAVEFORMATEX* requestedFormat = WaveFormatFromStorage(requestedFormatStorage);
    result.requestedFormat = FormatInfoFromWaveFormat(*requestedFormat);

    WAVEFORMATEX* mixFormat = nullptr;
    HRESULT hr = client->GetMixFormat(&mixFormat);
    if (SUCCEEDED(hr) && mixFormat != nullptr)
    {
        result.mixFormat = FormatInfoFromWaveFormat(*mixFormat);
    }

    WAVEFORMATEX* closestMatch = nullptr;
    hr = client->IsFormatSupported(AUDCLNT_SHAREMODE_SHARED, requestedFormat, &closestMatch);
    if (hr == S_OK)
    {
        result.exactFormatSupported = true;
        result.chosenFormatSupported = true;
        result.chosenFormat = result.requestedFormat;
        result.chosenFormatSource = "exact_float32_48k";
        chosenFormatStorage = std::move(requestedFormatStorage);
    }
    else if (hr == S_FALSE && closestMatch != nullptr)
    {
        result.closestMatchFormat = FormatInfoFromWaveFormat(*closestMatch);
        if (IsCompatibleClosestMatch(*closestMatch, layout, sampleRate))
        {
            result.chosenFormatSupported = true;
            result.chosenFormat = result.closestMatchFormat;
            result.chosenFormatSource = "closest_shared_match";
            chosenFormatStorage = CopyWaveFormat(*closestMatch);
        }
    }
    else if (FAILED(hr))
    {
        errorMessage = "IsFormatSupported failed: " + DescribeHr(hr);
    }

    if (!result.chosenFormatSupported && mixFormat != nullptr)
    {
        if (IsCompatibleClosestMatch(*mixFormat, layout, sampleRate))
        {
            result.chosenFormatSupported = true;
            result.chosenFormat = result.mixFormat;
            result.chosenFormatSource = "mix_format";
            chosenFormatStorage = CopyWaveFormat(*mixFormat);
        }
    }

    if (closestMatch != nullptr)
    {
        CoTaskMemFree(closestMatch);
    }
    if (mixFormat != nullptr)
    {
        CoTaskMemFree(mixFormat);
    }

    if (!result.chosenFormatSupported && errorMessage.empty())
    {
        errorMessage =
            "The default render endpoint does not support the requested shared-mode layout/sample-rate "
            "with a compatible PCM format.";
    }
    return result.chosenFormatSupported;
}

bool QueryPeriodInfo(
    IAudioClient3* client3,
    const WAVEFORMATEX& format,
    SharedModePeriodInfo& info,
    std::string& errorMessage)
{
    if (client3 == nullptr)
    {
        return true;
    }

    HRESULT hr = client3->GetSharedModeEnginePeriod(
        &format,
        &info.defaultPeriodFrames,
        &info.fundamentalPeriodFrames,
        &info.minPeriodFrames,
        &info.maxPeriodFrames);
    if (FAILED(hr))
    {
        errorMessage = "GetSharedModeEnginePeriod failed: " + DescribeHr(hr);
        return false;
    }
    return true;
}

bool WriteFramesToBuffer(
    BYTE* destinationBytes,
    const float* sourceFrames,
    const uint32_t frameCount,
    const int channelCount,
    const WAVEFORMATEX& format,
    std::string& errorMessage)
{
    const SampleFormatKind kind = ClassifyFormat(format);
    if (kind == SampleFormatKind::kFloat32)
    {
        std::memcpy(
            destinationBytes,
            sourceFrames,
            static_cast<std::size_t>(frameCount) * static_cast<std::size_t>(channelCount) * sizeof(float));
        return true;
    }

    if (kind == SampleFormatKind::kPcm16)
    {
        int16_t* destination = reinterpret_cast<int16_t*>(destinationBytes);
        const std::size_t sampleCount =
            static_cast<std::size_t>(frameCount) * static_cast<std::size_t>(channelCount);
        for (std::size_t index = 0; index < sampleCount; ++index)
        {
            const float sample = std::clamp(sourceFrames[index], -1.0f, 1.0f);
            destination[index] = static_cast<int16_t>(std::lrint(sample * 32767.0f));
        }
        return true;
    }

    errorMessage = "The selected shared-mode format is not writable by the current renderer.";
    return false;
}

} // namespace

struct WasapiSharedStream::Impl
{
    std::unique_ptr<ScopedComApartment> apartment;
    ClientContext clientContext;
    ScopedHandle eventHandle;
    ComPtr<IAudioRenderClient> renderClient;
    std::vector<std::byte> formatStorage;
    SharedModeFormatInfo formatInfo;
    SharedModePeriodInfo periodInfo;
    BedLayout layout = BedLayout::k7_1_4;
    uint32_t bufferFrameCount = 0;
    uint32_t sampleRate = 0;
};

WasapiSharedStream::WasapiSharedStream()
    : impl_(new Impl())
{
}

WasapiSharedStream::~WasapiSharedStream()
{
    Close();
    delete impl_;
}

bool WasapiSharedStream::Open(const BedLayout layout, const uint32_t sampleRate, std::string& errorMessage)
{
    Close();
    impl_->apartment = std::make_unique<ScopedComApartment>();
    if (FAILED(impl_->apartment->status) && impl_->apartment->status != RPC_E_CHANGED_MODE)
    {
        errorMessage = "CoInitializeEx failed: " + DescribeHr(impl_->apartment->status);
        return false;
    }

    if (!OpenDefaultAudioClient(impl_->clientContext, errorMessage))
    {
        return false;
    }

    SharedModeProbeResult probe;
    if (!ChooseSharedModeFormat(
            impl_->clientContext.client.Get(),
            layout,
            sampleRate,
            probe,
            impl_->formatStorage,
            errorMessage))
    {
        return false;
    }

    const WAVEFORMATEX* format = WaveFormatFromStorage(impl_->formatStorage);
    if (!QueryPeriodInfo(impl_->clientContext.client3.Get(), *format, impl_->periodInfo, errorMessage))
    {
        return false;
    }

    impl_->eventHandle.Reset(CreateEvent(nullptr, FALSE, FALSE, nullptr));
    if (!impl_->eventHandle.Valid())
    {
        errorMessage = "CreateEvent failed";
        return false;
    }

    HRESULT hr = E_FAIL;
    if (impl_->clientContext.client3)
    {
        const uint32_t periodFrames = impl_->periodInfo.defaultPeriodFrames;
        hr = impl_->clientContext.client3->InitializeSharedAudioStream(
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
            periodFrames,
            format,
            nullptr);
        if (FAILED(hr))
        {
            errorMessage = "InitializeSharedAudioStream failed: " + DescribeHr(hr);
            return false;
        }
    }
    else
    {
        hr = impl_->clientContext.client->Initialize(
            AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
            0,
            0,
            format,
            nullptr);
        if (FAILED(hr))
        {
            errorMessage = "IAudioClient::Initialize failed: " + DescribeHr(hr);
            return false;
        }
    }

    hr = impl_->clientContext.client->SetEventHandle(impl_->eventHandle.Get());
    if (FAILED(hr))
    {
        errorMessage = "SetEventHandle failed: " + DescribeHr(hr);
        return false;
    }

    hr = impl_->clientContext.client->GetBufferSize(&impl_->bufferFrameCount);
    if (FAILED(hr))
    {
        errorMessage = "GetBufferSize failed: " + DescribeHr(hr);
        return false;
    }

    hr = impl_->clientContext.client->GetService(IID_PPV_ARGS(&impl_->renderClient));
    if (FAILED(hr))
    {
        errorMessage = "GetService(IAudioRenderClient) failed: " + DescribeHr(hr);
        return false;
    }

    BYTE* initialBuffer = nullptr;
    hr = impl_->renderClient->GetBuffer(impl_->bufferFrameCount, &initialBuffer);
    if (FAILED(hr))
    {
        errorMessage = "IAudioRenderClient::GetBuffer failed during stream prime: " + DescribeHr(hr);
        return false;
    }
    hr = impl_->renderClient->ReleaseBuffer(impl_->bufferFrameCount, AUDCLNT_BUFFERFLAGS_SILENT);
    if (FAILED(hr))
    {
        errorMessage = "IAudioRenderClient::ReleaseBuffer failed during stream prime: " + DescribeHr(hr);
        return false;
    }

    hr = impl_->clientContext.client->Start();
    if (FAILED(hr))
    {
        errorMessage = "IAudioClient::Start failed: " + DescribeHr(hr);
        return false;
    }

    impl_->formatInfo = probe.chosenFormat;
    impl_->layout = layout;
    impl_->sampleRate = sampleRate;
    return true;
}

bool WasapiSharedStream::RenderInterleaved(
    const float* interleavedFrames,
    const uint32_t frameCount,
    std::string& errorMessage)
{
    if (!IsOpen())
    {
        errorMessage = "WASAPI shared-mode stream is not open.";
        return false;
    }
    if (frameCount == 0)
    {
        return true;
    }
    if (interleavedFrames == nullptr)
    {
        errorMessage = "renderInterleaved received a null buffer.";
        return false;
    }

    const int channelCount = this->ChannelCount();
    const WAVEFORMATEX& format = *WaveFormatFromStorage(impl_->formatStorage);
    uint32_t framesWritten = 0;

    while (framesWritten < frameCount)
    {
        const DWORD waitResult = WaitForSingleObject(impl_->eventHandle.Get(), kRenderWaitTimeoutMs);
        if (waitResult != WAIT_OBJECT_0)
        {
            errorMessage = "WASAPI render event wait failed or timed out.";
            return false;
        }

        UINT32 padding = 0;
        HRESULT hr = impl_->clientContext.client->GetCurrentPadding(&padding);
        if (FAILED(hr))
        {
            errorMessage = "GetCurrentPadding failed: " + DescribeHr(hr);
            return false;
        }
        if (padding > impl_->bufferFrameCount)
        {
            errorMessage = "GetCurrentPadding returned a value larger than the buffer size.";
            return false;
        }

        const uint32_t availableFrames = impl_->bufferFrameCount - padding;
        if (availableFrames == 0)
        {
            continue;
        }

        const uint32_t framesToWrite = std::min(availableFrames, frameCount - framesWritten);
        BYTE* destinationBytes = nullptr;
        hr = impl_->renderClient->GetBuffer(framesToWrite, &destinationBytes);
        if (FAILED(hr))
        {
            errorMessage = "IAudioRenderClient::GetBuffer failed: " + DescribeHr(hr);
            return false;
        }

        const float* source = interleavedFrames +
                              static_cast<std::size_t>(framesWritten) * static_cast<std::size_t>(channelCount);
        if (!WriteFramesToBuffer(destinationBytes, source, framesToWrite, channelCount, format, errorMessage))
        {
            impl_->renderClient->ReleaseBuffer(0, 0);
            return false;
        }

        hr = impl_->renderClient->ReleaseBuffer(framesToWrite, 0);
        if (FAILED(hr))
        {
            errorMessage = "IAudioRenderClient::ReleaseBuffer failed: " + DescribeHr(hr);
            return false;
        }
        framesWritten += framesToWrite;
    }

    return true;
}

void WasapiSharedStream::Close()
{
    if (impl_ == nullptr)
    {
        return;
    }

    if (impl_->clientContext.client)
    {
        impl_->clientContext.client->Stop();
        impl_->clientContext.client->Reset();
    }
    impl_->renderClient.Reset();
    impl_->eventHandle.Reset();
    impl_->clientContext.client3.Reset();
    impl_->clientContext.client.Reset();
    impl_->clientContext.endpoint.Reset();
    impl_->clientContext.endpointId.clear();
    impl_->clientContext.endpointName.clear();
    impl_->formatStorage.clear();
    impl_->formatInfo = {};
    impl_->periodInfo = {};
    impl_->layout = BedLayout::k7_1_4;
    impl_->bufferFrameCount = 0;
    impl_->sampleRate = 0;
    impl_->apartment.reset();
}

bool WasapiSharedStream::IsOpen() const
{
    return impl_ != nullptr && impl_->renderClient != nullptr;
}

BedLayout WasapiSharedStream::Layout() const
{
    return impl_->layout;
}

int WasapiSharedStream::ChannelCount() const
{
    return ChannelCountForLayout(impl_->layout);
}

uint32_t WasapiSharedStream::SampleRate() const
{
    return impl_->sampleRate;
}

uint32_t WasapiSharedStream::BufferFrameCount() const
{
    return impl_->bufferFrameCount;
}

const SharedModeFormatInfo& WasapiSharedStream::FormatInfo() const
{
    return impl_->formatInfo;
}

std::string WasapiSharedStream::EndpointId() const
{
    if (impl_ == nullptr)
    {
        return {};
    }
    return impl_->clientContext.endpointId;
}

std::string WasapiSharedStream::EndpointName() const
{
    if (impl_ == nullptr)
    {
        return {};
    }
    return impl_->clientContext.endpointName;
}

uint32_t WaveExtensibleChannelMask(const BedLayout layout)
{
    switch (layout)
    {
    case BedLayout::kStereo:
        return SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
    case BedLayout::k5_1:
        return SPEAKER_FRONT_LEFT |
               SPEAKER_FRONT_RIGHT |
               SPEAKER_FRONT_CENTER |
               SPEAKER_LOW_FREQUENCY |
               SPEAKER_SIDE_LEFT |
               SPEAKER_SIDE_RIGHT;
    case BedLayout::k7_1:
        return SPEAKER_FRONT_LEFT |
               SPEAKER_FRONT_RIGHT |
               SPEAKER_FRONT_CENTER |
               SPEAKER_LOW_FREQUENCY |
               SPEAKER_BACK_LEFT |
               SPEAKER_BACK_RIGHT |
               SPEAKER_SIDE_LEFT |
               SPEAKER_SIDE_RIGHT;
    case BedLayout::k7_1_4:
        return SPEAKER_FRONT_LEFT |
               SPEAKER_FRONT_RIGHT |
               SPEAKER_FRONT_CENTER |
               SPEAKER_LOW_FREQUENCY |
               SPEAKER_BACK_LEFT |
               SPEAKER_BACK_RIGHT |
               SPEAKER_SIDE_LEFT |
               SPEAKER_SIDE_RIGHT |
               SPEAKER_TOP_FRONT_LEFT |
               SPEAKER_TOP_FRONT_RIGHT |
               SPEAKER_TOP_BACK_LEFT |
               SPEAKER_TOP_BACK_RIGHT;
    }
    return WaveExtensibleChannelMask(BedLayout::k7_1_4);
}

std::vector<std::string> WaveExtensibleChannelNamesForLayout(const BedLayout layout)
{
    switch (layout)
    {
    case BedLayout::kStereo:
        return {"FL", "FR"};
    case BedLayout::k5_1:
        return {"FL", "FR", "FC", "LFE", "SL", "SR"};
    case BedLayout::k7_1:
        return {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR"};
    case BedLayout::k7_1_4:
        return {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR", "TFL", "TFR", "TBL", "TBR"};
    }
    return WaveExtensibleChannelNamesForLayout(BedLayout::k7_1_4);
}

SharedModeProbeResult ProbeDefaultSharedEndpoint(const BedLayout layout, const uint32_t sampleRate)
{
    SharedModeProbeResult result;
    ScopedComApartment apartment;
    if (FAILED(apartment.status) && apartment.status != RPC_E_CHANGED_MODE)
    {
        result.error = "CoInitializeEx failed: " + DescribeHr(apartment.status);
        return result;
    }

    ClientContext context;
    if (!OpenDefaultAudioClient(context, result.error))
    {
        return result;
    }

    result.endpointResolved = true;
    result.audioClientAvailable = true;
    result.audioClient3Available = context.client3 != nullptr;
    result.endpointId = context.endpointId;
    result.endpointName = context.endpointName;

    std::vector<std::byte> chosenFormatStorage;
    if (!ChooseSharedModeFormat(
            context.client.Get(),
            layout,
            sampleRate,
            result,
            chosenFormatStorage,
            result.error))
    {
        return result;
    }

    if (context.client3 && !QueryPeriodInfo(
                               context.client3.Get(),
                               *WaveFormatFromStorage(chosenFormatStorage),
                               result.periodInfo,
                               result.error))
    {
        return result;
    }

    return result;
}

SharedModeSelectionResult SelectBestSharedEndpoint(const BedLayout preferredLayout, const uint32_t sampleRate)
{
    SharedModeSelectionResult selection;
    bool hasProbe = false;
    for (const BedLayout candidateLayout : FallbackLayouts(preferredLayout))
    {
        SharedModeProbeResult probe = ProbeDefaultSharedEndpoint(candidateLayout, sampleRate);
        if (!hasProbe)
        {
            selection.selectedLayout = candidateLayout;
            selection.probe = probe;
            hasProbe = true;
        }
        if (probe.chosenFormatSupported)
        {
            selection.found = true;
            selection.selectedLayout = candidateLayout;
            selection.probe = std::move(probe);
            return selection;
        }
    }
    return selection;
}

} // namespace s2s::windows_audio
