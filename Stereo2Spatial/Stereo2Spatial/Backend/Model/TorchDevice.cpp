#include "Backend/Model/TorchDevice.h"

#include <ATen/DeviceAccelerator.h>
#include <torch/cuda.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <stdexcept>

namespace s2s::model
{
namespace
{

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

std::optional<double> DebugMaxCudaVramGiB()
{
    constexpr const char* kDebugMaxCudaVramEnv = "MAX_CUDA_VRAM";
    char* rawValue = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&rawValue, &length, kDebugMaxCudaVramEnv) != 0 || rawValue == nullptr)
    {
        return std::nullopt;
    }

    std::unique_ptr<char, decltype(&std::free)> ownedValue(rawValue, &std::free);
    try
    {
        return std::stod(ownedValue.get());
    }
    catch (...)
    {
        return std::nullopt;
    }
}

} // namespace

std::vector<std::string> DetectDevices()
{
    std::vector<std::string> devices{"cpu"};
    if (torch::cuda::is_available())
    {
        const auto count = static_cast<int>(torch::cuda::device_count());
        for (int index = 0; index < count; ++index)
        {
            devices.push_back("cuda:" + std::to_string(index));
        }
    }
    return devices;
}

std::string CanonicalizeDevicePreference(const std::string& devicePreference)
{
    const auto normalized = LowercaseAscii(devicePreference.empty() ? "auto" : devicePreference);
    if (normalized == "auto")
    {
        return torch::cuda::is_available() ? std::string("cuda:0") : std::string("cpu");
    }
    if (normalized == "cpu" || normalized == "cpu:0")
    {
        return "cpu";
    }
    if (normalized == "cuda")
    {
        if (!torch::cuda::is_available() || torch::cuda::device_count() <= 0)
        {
            throw std::runtime_error("CUDA was requested, but no CUDA device is available");
        }
        return "cuda:0";
    }
    if (normalized.rfind("cuda:", 0) == 0)
    {
        if (!torch::cuda::is_available())
        {
            throw std::runtime_error("CUDA was requested, but no CUDA device is available");
        }

        const auto index = std::stoi(normalized.substr(5));
        if (index < 0 || index >= static_cast<int>(torch::cuda::device_count()))
        {
            throw std::runtime_error("Requested CUDA device is not available: " + normalized);
        }
        return normalized;
    }

    throw std::runtime_error("Unsupported device preference: " + devicePreference);
}

torch::Device BuildTorchDevice(const std::string& canonicalDevice)
{
    if (canonicalDevice == "cpu")
    {
        return torch::Device(torch::kCPU);
    }

    const auto index = std::stoi(canonicalDevice.substr(5));
    return torch::Device(torch::kCUDA, static_cast<c10::DeviceIndex>(index));
}

bool DeviceSupportsCudaBFloat16(const torch::Device& device)
{
    if (!device.is_cuda())
    {
        return false;
    }

    const auto index = device.index();
    if (index < 0)
    {
        return false;
    }

    try
    {
        const auto capability = at::accelerator::getDeviceCapability(index);
        return capability.capability_data.supported_scalar_types.has_BFloat16 != 0;
    }
    catch (...)
    {
        return false;
    }
}

double DetectedAcceleratorMemoryGiB(const torch::Device& device)
{
    if (const auto debugValue = DebugMaxCudaVramGiB(); debugValue.has_value())
    {
        return *debugValue;
    }

    if (!device.is_cuda())
    {
        return 0.0;
    }

    const auto index = device.index();
    if (index < 0)
    {
        return 0.0;
    }

    try
    {
        const auto [availableBytes, totalBytes] = at::accelerator::getMemoryInfo(index);
        const auto candidateBytes = totalBytes > 0 ? totalBytes : availableBytes;
        if (candidateBytes == 0)
        {
            return 0.0;
        }
        return static_cast<double>(candidateBytes) /
               static_cast<double>(1024ULL * 1024ULL * 1024ULL);
    }
    catch (...)
    {
        return 0.0;
    }
}

double DetectedAcceleratorAvailableMemoryGiB(const torch::Device& device)
{
    if (const auto debugValue = DebugMaxCudaVramGiB(); debugValue.has_value())
    {
        return *debugValue;
    }

    if (!device.is_cuda())
    {
        return 0.0;
    }

    const auto index = device.index();
    if (index < 0)
    {
        return 0.0;
    }

    try
    {
        const auto [availableBytes, totalBytes] = at::accelerator::getMemoryInfo(index);
        const auto candidateBytes = availableBytes > 0 ? availableBytes : totalBytes;
        if (candidateBytes == 0)
        {
            return 0.0;
        }
        return static_cast<double>(candidateBytes) /
               static_cast<double>(1024ULL * 1024ULL * 1024ULL);
    }
    catch (...)
    {
        return 0.0;
    }
}

void EmptyDeviceCache(const torch::Device& device)
{
    if (device.type() != c10::DeviceType::CUDA || !torch::cuda::is_available())
    {
        return;
    }
    at::accelerator::emptyCache();
}

std::string TorchDTypeName(const torch::Dtype dtype)
{
    switch (dtype)
    {
    case torch::kFloat16:
        return "fp16";
    case torch::kFloat32:
        return "fp32";
    case torch::kFloat64:
        return "fp64";
    case torch::kBFloat16:
        return "bf16";
    case torch::kBool:
        return "bool";
    case torch::kInt8:
        return "int8";
    case torch::kInt16:
        return "int16";
    case torch::kInt32:
        return "int32";
    case torch::kInt64:
        return "int64";
    default:
        return c10::toString(static_cast<c10::ScalarType>(dtype));
    }
}

std::string ModelComputeProfileName(const ModelComputeProfile profile)
{
    switch (profile)
    {
    case ModelComputeProfile::kParity:
        return "parity_fp32";
    case ModelComputeProfile::kRuntime:
        return "runtime_auto";
    }

    return "unknown";
}

ModelComputePolicy ResolveModelComputePolicy(
    const std::string& devicePreference,
    const ModelComputeProfile profile)
{
    ModelComputePolicy policy;
    policy.canonicalDevice = CanonicalizeDevicePreference(devicePreference);
    policy.device = BuildTorchDevice(policy.canonicalDevice);
    policy.cudaBFloat16Supported = DeviceSupportsCudaBFloat16(policy.device);

    switch (profile)
    {
    case ModelComputeProfile::kParity:
        policy.spatialDiTDType = torch::kFloat32;
        policy.earVaeDType = torch::kFloat32;
        break;
    case ModelComputeProfile::kRuntime:
        policy.spatialDiTDType =
            policy.cudaBFloat16Supported ? torch::kBFloat16 : torch::kFloat32;
        // EAR-VAE stays in fp32 because reduced precision regresses inference stability.
        policy.earVaeDType = torch::kFloat32;
        break;
    }

    return policy;
}

} // namespace s2s::model
