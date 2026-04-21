#pragma once

#include <filesystem>
#include <mutex>
#include <optional>
#include <string>

#include <torch/torch.h>

#include "Backend/Model/EarVaeConfig.h"
#include "Backend/Model/EarVaeModel.h"
#include "Backend/Model/EarVaeWeights.h"
#include "Backend/Model/TorchDevice.h"

namespace s2s::model
{

struct EarVaeActiveModelInfo
{
    bool loaded = false;
    std::filesystem::path bundleRoot;
    std::filesystem::path vaeConfigPath;
    std::filesystem::path vaeWeightsPath;
    std::string canonicalDevice;
    std::string computeDType;
    bool reusedSession = false;
};

struct EarVaeLoadResult
{
    EarVaeActiveModelInfo info;
    EarVaeRuntimeConfig runtimeConfig;
    EarVaeWeightLoadReport weightLoadReport;
};

class EarVaeModelManager
{
  public:
    EarVaeLoadResult LoadModel(
        const std::filesystem::path& bundlePath,
        const std::string& devicePreference = "auto",
        bool strictWeights = true,
        ModelComputeProfile computeProfile = ModelComputeProfile::kParity);

    EarVaeActiveModelInfo UnloadActiveModel();
    EarVaeActiveModelInfo ActiveModelInfo() const;
    EarVaeRuntimeConfig ActiveRuntimeConfig() const;
    EarVaeWeightLoadReport ActiveWeightLoadReport() const;

    torch::Tensor Encode(const torch::Tensor& audio, bool useSample = false);
    torch::Tensor Decode(const torch::Tensor& latents);

  private:
    struct ActiveModelState
    {
        std::filesystem::path bundleRoot;
        std::string canonicalDevice;
        torch::Device device;
        torch::Dtype computeDType = torch::kFloat32;
        EarVaeRuntimeConfig runtimeConfig;
        EarVaeWeightLoadReport weightLoadReport;
        EarVae model;
    };

    static std::filesystem::path CanonicalizeExistingPath(
        const std::filesystem::path& path,
        const char* description);
    EarVaeActiveModelInfo MakeInfoLocked() const;
    ActiveModelState& RequireActiveModelLocked();
    const ActiveModelState& RequireActiveModelLocked() const;

    mutable std::mutex mutex_;
    std::optional<ActiveModelState> activeModel_;
};

} // namespace s2s::model
