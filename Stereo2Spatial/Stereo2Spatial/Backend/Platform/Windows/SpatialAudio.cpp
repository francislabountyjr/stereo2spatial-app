#include "Backend/Platform/Windows/SpatialAudio.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmdeviceapi.h>
#include <propidl.h>
#include <functiondiscoverykeys_devpkey.h>
#include <ksmedia.h>
#include <spatialaudioclient.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <optional>
#include <memory>
#include <string_view>
#include <vector>

namespace s2s::windows_audio
{
namespace
{

using Microsoft::WRL::ComPtr;

constexpr DWORD kRenderWaitTimeoutMs = 1000;

enum class SampleFormatKind
{
    kUnknown,
    kFloat32Mono,
    kPcm16Mono,
};

struct LayoutDescriptor
{
    BedLayout layout;
    const char* id;
    std::vector<AudioObjectType> channelTypes;
    std::vector<const char*> channelNames;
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
    ComPtr<ISpatialAudioClient> client;
    ComPtr<ISpatialAudioClient2> client2;
    std::string endpointId;
    std::string endpointName;
};

const LayoutDescriptor& LayoutDescriptorFor(const BedLayout layout)
{
    static const LayoutDescriptor kLayout51 = {
        BedLayout::k5_1,
        "5.1",
        {
            AudioObjectType_FrontLeft,
            AudioObjectType_FrontRight,
            AudioObjectType_FrontCenter,
            AudioObjectType_LowFrequency,
            AudioObjectType_SideLeft,
            AudioObjectType_SideRight,
        },
        {"FL", "FR", "FC", "LFE", "SL", "SR"},
    };

    static const LayoutDescriptor kLayoutStereo = {
        BedLayout::kStereo,
        "stereo",
        {
            AudioObjectType_FrontLeft,
            AudioObjectType_FrontRight,
        },
        {"FL", "FR"},
    };

    static const LayoutDescriptor kLayout71 = {
        BedLayout::k7_1,
        "7.1",
        {
            AudioObjectType_FrontLeft,
            AudioObjectType_FrontRight,
            AudioObjectType_FrontCenter,
            AudioObjectType_LowFrequency,
            AudioObjectType_SideLeft,
            AudioObjectType_SideRight,
            AudioObjectType_BackLeft,
            AudioObjectType_BackRight,
        },
        {"FL", "FR", "FC", "LFE", "SL", "SR", "BL", "BR"},
    };

    static const LayoutDescriptor kLayout714 = {
        BedLayout::k7_1_4,
        "7.1.4",
        {
            AudioObjectType_FrontLeft,
            AudioObjectType_FrontRight,
            AudioObjectType_FrontCenter,
            AudioObjectType_LowFrequency,
            AudioObjectType_SideLeft,
            AudioObjectType_SideRight,
            AudioObjectType_BackLeft,
            AudioObjectType_BackRight,
            AudioObjectType_TopFrontLeft,
            AudioObjectType_TopFrontRight,
            AudioObjectType_TopBackLeft,
            AudioObjectType_TopBackRight,
        },
        {"FL", "FR", "FC", "LFE", "SL", "SR", "BL", "BR", "TFL", "TFR", "TBL", "TBR"},
    };

    switch (layout)
    {
    case BedLayout::kStereo:
        return kLayoutStereo;
    case BedLayout::k5_1:
        return kLayout51;
    case BedLayout::k7_1:
        return kLayout71;
    case BedLayout::k7_1_4:
        return kLayout714;
    }
    return kLayout714;
}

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

uint32_t MakeMask(const std::vector<AudioObjectType>& channelTypes)
{
    uint32_t mask = 0;
    for (const AudioObjectType channelType : channelTypes)
    {
        mask |= static_cast<uint32_t>(channelType);
    }
    return mask;
}

bool LayoutSupported(const uint32_t nativeMask, const LayoutDescriptor& layout)
{
    const uint32_t requestedMask = MakeMask(layout.channelTypes);
    return (requestedMask & nativeMask) == requestedMask;
}

SampleFormatKind ClassifyFormat(const WAVEFORMATEX& format)
{
    auto classifyMono = [&](const uint16_t bitsPerSample, const bool isFloat)
    {
        if (format.nChannels != 1)
        {
            return SampleFormatKind::kUnknown;
        }
        if (isFloat && bitsPerSample == 32)
        {
            return SampleFormatKind::kFloat32Mono;
        }
        if (!isFloat && bitsPerSample == 16)
        {
            return SampleFormatKind::kPcm16Mono;
        }
        return SampleFormatKind::kUnknown;
    };

    if (format.wFormatTag == WAVE_FORMAT_IEEE_FLOAT)
    {
        return classifyMono(format.wBitsPerSample, true);
    }
    if (format.wFormatTag == WAVE_FORMAT_PCM)
    {
        return classifyMono(format.wBitsPerSample, false);
    }
    if (format.wFormatTag == WAVE_FORMAT_EXTENSIBLE && format.cbSize >= 22)
    {
        const auto& extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(format);
        if (extensible.SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT)
        {
            return classifyMono(extensible.Format.wBitsPerSample, true);
        }
        if (extensible.SubFormat == KSDATAFORMAT_SUBTYPE_PCM)
        {
            return classifyMono(extensible.Format.wBitsPerSample, false);
        }
    }
    return SampleFormatKind::kUnknown;
}

ObjectFormatInfo FormatInfoFromWaveFormat(const WAVEFORMATEX& format, const SampleFormatKind kind)
{
    ObjectFormatInfo info;
    info.formatTag = format.wFormatTag;
    info.channels = format.nChannels;
    info.sampleRate = format.nSamplesPerSec;
    info.bitsPerSample = format.wBitsPerSample;
    info.blockAlign = format.nBlockAlign;
    info.avgBytesPerSec = format.nAvgBytesPerSec;
    info.cbSize = format.cbSize;
    switch (kind)
    {
    case SampleFormatKind::kFloat32Mono:
        info.sampleType = "float32_mono";
        break;
    case SampleFormatKind::kPcm16Mono:
        info.sampleType = "pcm16_mono";
        break;
    default:
        info.sampleType = "unsupported";
        break;
    }
    return info;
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

bool OpenDefaultSpatialClient(ClientContext& context, std::string& errorMessage)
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
        __uuidof(ISpatialAudioClient),
        CLSCTX_INPROC_SERVER,
        nullptr,
        reinterpret_cast<void**>(context.client.GetAddressOf()));
    if (FAILED(hr))
    {
        errorMessage = "IMMDevice::Activate(ISpatialAudioClient) failed: " + DescribeHr(hr);
        return false;
    }

    context.client.As(&context.client2);
    return true;
}

bool ChooseObjectFormat(
    ISpatialAudioClient* client,
    ProbeResult& result,
    std::vector<std::byte>& preferredFormatStorage,
    std::string& preferredFormatSource,
    std::string& errorMessage)
{
    WAVEFORMATEX monoFloat48k = {};
    monoFloat48k.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    monoFloat48k.nChannels = 1;
    monoFloat48k.nSamplesPerSec = 48000;
    monoFloat48k.wBitsPerSample = 32;
    monoFloat48k.nBlockAlign = 4;
    monoFloat48k.nAvgBytesPerSec = monoFloat48k.nSamplesPerSec * monoFloat48k.nBlockAlign;
    monoFloat48k.cbSize = 0;

    if (SUCCEEDED(client->IsAudioObjectFormatSupported(&monoFloat48k)))
    {
        result.monoFloat48kSupported = true;
        preferredFormatStorage = CopyWaveFormat(monoFloat48k);
        preferredFormatSource = "explicit_mono_float_48k";
    }

    ComPtr<IAudioFormatEnumerator> enumerator;
    HRESULT hr = client->GetSupportedAudioObjectFormatEnumerator(&enumerator);
    if (FAILED(hr))
    {
        errorMessage = "GetSupportedAudioObjectFormatEnumerator failed: " + DescribeHr(hr);
        return false;
    }

    UINT32 count = 0;
    hr = enumerator->GetCount(&count);
    if (FAILED(hr))
    {
        errorMessage = "IAudioFormatEnumerator::GetCount failed: " + DescribeHr(hr);
        return false;
    }

    std::optional<std::vector<std::byte>> fallbackFormat;
    for (UINT32 index = 0; index < count; ++index)
    {
        WAVEFORMATEX* format = nullptr;
        hr = enumerator->GetFormat(index, &format);
        if (FAILED(hr) || format == nullptr)
        {
            continue;
        }

        const SampleFormatKind kind = ClassifyFormat(*format);
        result.supportedObjectFormats.push_back(FormatInfoFromWaveFormat(*format, kind));
        if (!fallbackFormat.has_value() && kind != SampleFormatKind::kUnknown)
        {
            fallbackFormat = CopyWaveFormat(*format);
        }
        CoTaskMemFree(format);
    }

    if (preferredFormatStorage.empty())
    {
        if (!fallbackFormat.has_value())
        {
            errorMessage =
                "The spatial endpoint did not advertise a mono object format this renderer can write.";
            return false;
        }
        preferredFormatStorage = std::move(*fallbackFormat);
        preferredFormatSource = "format_enumerator_fallback";
    }

    const SampleFormatKind preferredKind = ClassifyFormat(*WaveFormatFromStorage(preferredFormatStorage));
    result.preferredObjectFormat =
        FormatInfoFromWaveFormat(*WaveFormatFromStorage(preferredFormatStorage), preferredKind);
    result.preferredFormatSource = preferredFormatSource;
    return true;
}

bool CheckStreamAvailability(
    ISpatialAudioClient* client,
    const WAVEFORMATEX& objectFormat,
    const uint32_t staticObjectMask,
    const AUDIO_STREAM_CATEGORY category)
{
    ScopedHandle eventHandle(CreateEvent(nullptr, FALSE, FALSE, nullptr));
    if (!eventHandle.Valid())
    {
        return false;
    }

    SpatialAudioObjectRenderStreamActivationParams params = {};
    params.ObjectFormat = const_cast<WAVEFORMATEX*>(&objectFormat);
    params.StaticObjectTypeMask = static_cast<AudioObjectType>(staticObjectMask);
    params.MinDynamicObjectCount = 0;
    params.MaxDynamicObjectCount = 0;
    params.Category = category;
    params.EventHandle = eventHandle.Get();
    params.NotifyObject = nullptr;

    PROPVARIANT activation;
    PropVariantInit(&activation);
    activation.vt = VT_BLOB;
    activation.blob.cbSize = sizeof(params);
    activation.blob.pBlobData = reinterpret_cast<BYTE*>(&params);
    return SUCCEEDED(
        client->IsSpatialAudioStreamAvailable(
            __uuidof(ISpatialAudioObjectRenderStream),
            &activation));
}

bool WriteSamplesToBuffer(
    BYTE* destinationBytes,
    const UINT32 destinationByteCount,
    const float* source,
    const UINT32 frameCount,
    const WAVEFORMATEX& objectFormat,
    std::string& errorMessage)
{
    const SampleFormatKind kind = ClassifyFormat(objectFormat);
    const UINT32 destinationFrames = destinationByteCount / objectFormat.nBlockAlign;
    if (frameCount > destinationFrames)
    {
        errorMessage = "Render pass frame count exceeded the spatial engine quantum.";
        return false;
    }

    if (kind == SampleFormatKind::kFloat32Mono)
    {
        float* destination = reinterpret_cast<float*>(destinationBytes);
        std::memcpy(destination, source, frameCount * sizeof(float));
        std::fill(destination + frameCount, destination + destinationFrames, 0.0f);
        return true;
    }

    if (kind == SampleFormatKind::kPcm16Mono)
    {
        int16_t* destination = reinterpret_cast<int16_t*>(destinationBytes);
        for (UINT32 index = 0; index < frameCount; ++index)
        {
            const float sample = std::clamp(source[index], -1.0f, 1.0f);
            destination[index] = static_cast<int16_t>(std::lrint(sample * 32767.0f));
        }
        std::fill(destination + frameCount, destination + destinationFrames, static_cast<int16_t>(0));
        return true;
    }

    errorMessage = "The selected spatial object format is not writable by the current renderer.";
    return false;
}

} // namespace

struct SpatialBedStream::Impl
{
    std::unique_ptr<ScopedComApartment> apartment;
    ClientContext clientContext;
    ScopedHandle eventHandle;
    ComPtr<ISpatialAudioObjectRenderStream> stream;
    std::vector<ComPtr<ISpatialAudioObject>> objects;
    std::vector<AudioObjectType> channelTypes;
    std::vector<std::byte> objectFormatStorage;
    s2s::windows_audio::ObjectFormatInfo objectFormatInfo;
    BedLayout layout = BedLayout::k7_1_4;
    uint32_t framesPerBuffer = 0;
};

SpatialBedStream::SpatialBedStream()
    : impl_(new Impl())
{
}

SpatialBedStream::~SpatialBedStream()
{
    Close();
    delete impl_;
}

bool SpatialBedStream::Open(const OpenStreamConfig& config, std::string& errorMessage)
{
    Close();
    impl_->apartment = std::make_unique<ScopedComApartment>();
    if (FAILED(impl_->apartment->status) && impl_->apartment->status != RPC_E_CHANGED_MODE)
    {
        errorMessage = "CoInitializeEx failed: " + DescribeHr(impl_->apartment->status);
        return false;
    }

    if (!OpenDefaultSpatialClient(impl_->clientContext, errorMessage))
    {
        return false;
    }

    ProbeResult scratchProbe;
    std::string preferredFormatSource;
    if (!ChooseObjectFormat(
            impl_->clientContext.client.Get(),
            scratchProbe,
            impl_->objectFormatStorage,
            preferredFormatSource,
            errorMessage))
    {
        return false;
    }

    impl_->objectFormatInfo = scratchProbe.preferredObjectFormat;
    impl_->layout = config.layout;
    const LayoutDescriptor descriptor = LayoutDescriptorFor(config.layout);
    impl_->channelTypes = descriptor.channelTypes;

    AudioObjectType nativeMask = AudioObjectType_None;
    HRESULT hr = impl_->clientContext.client->GetNativeStaticObjectTypeMask(&nativeMask);
    if (FAILED(hr))
    {
        errorMessage = "GetNativeStaticObjectTypeMask failed: " + DescribeHr(hr);
        return false;
    }
    if (!LayoutSupported(static_cast<uint32_t>(nativeMask), descriptor))
    {
        errorMessage =
            "The current spatial renderer does not expose the requested static bed " +
            std::string(descriptor.id) + ".";
        return false;
    }

    const WAVEFORMATEX* objectFormat = WaveFormatFromStorage(impl_->objectFormatStorage);
    hr = impl_->clientContext.client->GetMaxFrameCount(objectFormat, &impl_->framesPerBuffer);
    if (FAILED(hr))
    {
        errorMessage = "GetMaxFrameCount failed: " + DescribeHr(hr);
        return false;
    }

    impl_->eventHandle.Reset(CreateEvent(nullptr, FALSE, FALSE, nullptr));
    if (!impl_->eventHandle.Valid())
    {
        errorMessage = "CreateEvent failed";
        return false;
    }

    SpatialAudioObjectRenderStreamActivationParams params = {};
    params.ObjectFormat = const_cast<WAVEFORMATEX*>(objectFormat);
    params.StaticObjectTypeMask = static_cast<AudioObjectType>(MakeMask(descriptor.channelTypes));
    params.MinDynamicObjectCount = 0;
    params.MaxDynamicObjectCount = 0;
    params.Category = config.category;
    params.EventHandle = impl_->eventHandle.Get();
    params.NotifyObject = nullptr;

    PROPVARIANT activation;
    PropVariantInit(&activation);
    activation.vt = VT_BLOB;
    activation.blob.cbSize = sizeof(params);
    activation.blob.pBlobData = reinterpret_cast<BYTE*>(&params);

    hr = impl_->clientContext.client->ActivateSpatialAudioStream(
        &activation,
        __uuidof(ISpatialAudioObjectRenderStream),
        reinterpret_cast<void**>(impl_->stream.GetAddressOf()));
    if (FAILED(hr))
    {
        errorMessage = "ActivateSpatialAudioStream failed: " + DescribeHr(hr);
        return false;
    }

    hr = impl_->stream->Start();
    if (FAILED(hr))
    {
        errorMessage = "ISpatialAudioObjectRenderStream::Start failed: " + DescribeHr(hr);
        impl_->stream.Reset();
        return false;
    }

    impl_->objects.assign(impl_->channelTypes.size(), {});
    return true;
}

bool SpatialBedStream::RenderPass(
    const std::vector<const float*>& channelPlanes,
    const uint32_t frameCount,
    const bool endOfStream,
    std::string& errorMessage)
{
    if (!IsOpen())
    {
        errorMessage = "Spatial bed stream is not open.";
        return false;
    }
    if (channelPlanes.size() != impl_->channelTypes.size())
    {
        errorMessage = "Channel plane count did not match the opened bed layout.";
        return false;
    }

    const DWORD waitResult = WaitForSingleObject(impl_->eventHandle.Get(), kRenderWaitTimeoutMs);
    if (waitResult != WAIT_OBJECT_0)
    {
        errorMessage = "Spatial render event wait failed or timed out.";
        return false;
    }

    UINT32 availableDynamicObjectCount = 0;
    UINT32 framesPerBuffer = 0;
    HRESULT hr = impl_->stream->BeginUpdatingAudioObjects(
        &availableDynamicObjectCount,
        &framesPerBuffer);
    if (FAILED(hr))
    {
        errorMessage = "BeginUpdatingAudioObjects failed: " + DescribeHr(hr);
        return false;
    }

    impl_->framesPerBuffer = framesPerBuffer;
    if (frameCount > framesPerBuffer)
    {
        impl_->stream->EndUpdatingAudioObjects();
        errorMessage = "Requested render frame count exceeded framesPerBuffer.";
        return false;
    }

    const WAVEFORMATEX& objectFormat = *WaveFormatFromStorage(impl_->objectFormatStorage);
    for (std::size_t index = 0; index < impl_->channelTypes.size(); ++index)
    {
        if (!impl_->objects[index])
        {
            hr = impl_->stream->ActivateSpatialAudioObject(
                impl_->channelTypes[index],
                &impl_->objects[index]);
            if (FAILED(hr))
            {
                impl_->stream->EndUpdatingAudioObjects();
                errorMessage = "ActivateSpatialAudioObject failed: " + DescribeHr(hr);
                return false;
            }
        }

        BYTE* destinationBytes = nullptr;
        UINT32 destinationByteCount = 0;
        hr = impl_->objects[index]->GetBuffer(&destinationBytes, &destinationByteCount);
        if (FAILED(hr))
        {
            impl_->stream->EndUpdatingAudioObjects();
            errorMessage = "ISpatialAudioObject::GetBuffer failed: " + DescribeHr(hr);
            return false;
        }

        if (!WriteSamplesToBuffer(
                destinationBytes,
                destinationByteCount,
                channelPlanes[index],
                frameCount,
                objectFormat,
                errorMessage))
        {
            impl_->stream->EndUpdatingAudioObjects();
            return false;
        }

        if (endOfStream)
        {
            hr = impl_->objects[index]->SetEndOfStream(frameCount);
            if (FAILED(hr))
            {
                impl_->stream->EndUpdatingAudioObjects();
                errorMessage = "ISpatialAudioObject::SetEndOfStream failed: " + DescribeHr(hr);
                return false;
            }
            impl_->objects[index].Reset();
        }
    }

    hr = impl_->stream->EndUpdatingAudioObjects();
    if (FAILED(hr))
    {
        errorMessage = "EndUpdatingAudioObjects failed: " + DescribeHr(hr);
        return false;
    }
    return true;
}

void SpatialBedStream::Close()
{
    if (impl_ == nullptr)
    {
        return;
    }

    if (impl_->stream)
    {
        impl_->stream->Stop();
        impl_->stream->Reset();
        impl_->stream.Reset();
    }
    impl_->objects.clear();
    impl_->eventHandle.Reset();
    impl_->clientContext.client2.Reset();
    impl_->clientContext.client.Reset();
    impl_->clientContext.endpoint.Reset();
    impl_->clientContext.endpointId.clear();
    impl_->clientContext.endpointName.clear();
    impl_->objectFormatStorage.clear();
    impl_->objectFormatInfo = {};
    impl_->channelTypes.clear();
    impl_->framesPerBuffer = 0;
    impl_->layout = BedLayout::k7_1_4;
    impl_->apartment.reset();
}

bool SpatialBedStream::IsOpen() const
{
    return impl_ != nullptr && impl_->stream != nullptr;
}

BedLayout SpatialBedStream::Layout() const
{
    return impl_->layout;
}

uint32_t SpatialBedStream::FramesPerBuffer() const
{
    return impl_->framesPerBuffer;
}

const ObjectFormatInfo& SpatialBedStream::ObjectFormatInfo() const
{
    return impl_->objectFormatInfo;
}

int SpatialBedStream::ChannelCount() const
{
    return static_cast<int>(impl_->channelTypes.size());
}

std::string SpatialBedStream::EndpointId() const
{
    if (impl_ == nullptr)
    {
        return {};
    }
    return impl_->clientContext.endpointId;
}

std::string SpatialBedStream::EndpointName() const
{
    if (impl_ == nullptr)
    {
        return {};
    }
    return impl_->clientContext.endpointName;
}

std::string ToString(const BedLayout layout)
{
    return LayoutDescriptorFor(layout).id;
}

bool TryParseBedLayout(const std::string& value, BedLayout& layout)
{
    if (value == "stereo" || value == "2.0")
    {
        layout = BedLayout::kStereo;
        return true;
    }
    if (value == "5.1")
    {
        layout = BedLayout::k5_1;
        return true;
    }
    if (value == "7.1")
    {
        layout = BedLayout::k7_1;
        return true;
    }
    if (value == "7.1.4")
    {
        layout = BedLayout::k7_1_4;
        return true;
    }
    return false;
}

std::vector<std::string> ChannelNamesForLayout(const BedLayout layout)
{
    const LayoutDescriptor& descriptor = LayoutDescriptorFor(layout);
    std::vector<std::string> channelNames;
    channelNames.reserve(descriptor.channelNames.size());
    for (const char* channelName : descriptor.channelNames)
    {
        channelNames.emplace_back(channelName);
    }
    return channelNames;
}

ProbeResult ProbeDefaultEndpoint(const BedLayout preferredLayout, const AUDIO_STREAM_CATEGORY category)
{
    ProbeResult result;
    ScopedComApartment apartment;
    if (FAILED(apartment.status) && apartment.status != RPC_E_CHANGED_MODE)
    {
        result.error = "CoInitializeEx failed: " + DescribeHr(apartment.status);
        return result;
    }

    ClientContext context;
    if (!OpenDefaultSpatialClient(context, result.error))
    {
        return result;
    }

    result.endpointResolved = true;
    result.spatialClientAvailable = true;
    result.endpointId = context.endpointId;
    result.endpointName = context.endpointName;

    AudioObjectType nativeMask = AudioObjectType_None;
    if (SUCCEEDED(context.client->GetNativeStaticObjectTypeMask(&nativeMask)))
    {
        result.nativeStaticObjectMask = static_cast<uint32_t>(nativeMask);
    }

    UINT32 maxDynamicObjects = 0;
    if (SUCCEEDED(context.client->GetMaxDynamicObjectCount(&maxDynamicObjects)))
    {
        result.maxDynamicObjectCount = maxDynamicObjects;
    }

    for (const BedLayout layout : {
             BedLayout::kStereo,
             BedLayout::k5_1,
             BedLayout::k7_1,
             BedLayout::k7_1_4})
    {
        const LayoutDescriptor descriptor = LayoutDescriptorFor(layout);
        LayoutProbeInfo info;
        info.id = descriptor.id;
        info.requestedMask = MakeMask(descriptor.channelTypes);
        info.nativeSupported = LayoutSupported(result.nativeStaticObjectMask, descriptor);
        for (const char* name : descriptor.channelNames)
        {
            info.channelNames.emplace_back(name);
        }
        result.layouts.push_back(std::move(info));
    }

    std::vector<std::byte> preferredFormatStorage;
    std::string preferredFormatSource;
    if (!ChooseObjectFormat(
            context.client.Get(),
            result,
            preferredFormatStorage,
            preferredFormatSource,
            result.error))
    {
        return result;
    }

    const WAVEFORMATEX* preferredFormat = WaveFormatFromStorage(preferredFormatStorage);
    const LayoutDescriptor preferredDescriptor = LayoutDescriptorFor(preferredLayout);
    result.preferredStreamPreflightAvailable = CheckStreamAvailability(
        context.client.Get(),
        *preferredFormat,
        MakeMask(preferredDescriptor.channelTypes),
        category);

    UINT32 maxFrameCount = 0;
    if (SUCCEEDED(context.client->GetMaxFrameCount(preferredFormat, &maxFrameCount)))
    {
        result.preferredMaxFrameCount = maxFrameCount;
    }

    if (context.client2)
    {
        BOOL offloadCapable = FALSE;
        if (SUCCEEDED(context.client2->IsOffloadCapable(category, &offloadCapable)))
        {
            result.offloadCapable = offloadCapable == TRUE;
        }
        UINT32 offloadFrameCount = 0;
        if (SUCCEEDED(context.client2->GetMaxFrameCountForCategory(
                category,
                result.offloadCapable,
                preferredFormat,
                &offloadFrameCount)))
        {
            result.offloadMaxFrameCount = offloadFrameCount;
        }
    }

    return result;
}

} // namespace s2s::windows_audio
