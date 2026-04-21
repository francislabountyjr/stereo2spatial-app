#pragma once

#include <string>
#include <vector>

#include <torch/torch.h>

namespace s2s::model
{

enum class ModelComputeProfile
{
    kParity,
    kRuntime,
};

struct ModelComputePolicy
{
    std::string canonicalDevice;
    torch::Device device = torch::Device(torch::kCPU);
    torch::Dtype spatialDiTDType = torch::kFloat32;
    torch::Dtype earVaeDType = torch::kFloat32;
    bool cudaBFloat16Supported = false;
};

std::vector<std::string> DetectDevices();
std::string CanonicalizeDevicePreference(const std::string& devicePreference);
torch::Device BuildTorchDevice(const std::string& canonicalDevice);
bool DeviceSupportsCudaBFloat16(const torch::Device& device);
double DetectedAcceleratorMemoryGiB(const torch::Device& device);
double DetectedAcceleratorAvailableMemoryGiB(const torch::Device& device);
void EmptyDeviceCache(const torch::Device& device);
std::string TorchDTypeName(torch::Dtype dtype);
std::string ModelComputeProfileName(ModelComputeProfile profile);
ModelComputePolicy ResolveModelComputePolicy(
    const std::string& devicePreference,
    ModelComputeProfile profile = ModelComputeProfile::kParity);

} // namespace s2s::model
