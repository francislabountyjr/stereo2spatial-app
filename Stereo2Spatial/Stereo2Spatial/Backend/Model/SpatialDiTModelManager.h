#pragma once

#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <tuple>

#include "Backend/Model/SpatialDiTConfig.h"
#include "Backend/Model/SpatialDiTModel.h"
#include "Backend/Model/SpatialDiTWeights.h"
#include "Backend/Model/TorchDevice.h"
#include "Backend/Model/WaveformSpatialDiTModel.h"
#include "Backend/Model/WaveformSpatialDiTWeights.h"

namespace s2s::model
{

struct SpatialDiTActiveModelInfo
{
    bool loaded = false;
    std::filesystem::path bundleRoot;
    std::filesystem::path modelWeightsPath;
    std::string canonicalDevice;
    std::string computeDType;
    bool reusedSession = false;
};

struct SpatialDiTLoadResult
{
    SpatialDiTActiveModelInfo info;
    SpatialBundleRuntimeConfig runtimeConfig;
    SpatialDiTWeightLoadReport weightLoadReport;
};

class SpatialDiTModelManager
{
  public:
    SpatialDiTLoadResult LoadModel(
        const std::filesystem::path& bundlePath,
        const std::string& devicePreference = "auto",
        bool strictWeights = true,
        ModelComputeProfile computeProfile = ModelComputeProfile::kParity);

    SpatialDiTActiveModelInfo UnloadActiveModel();
    SpatialDiTActiveModelInfo ActiveModelInfo() const;
    SpatialBundleRuntimeConfig ActiveRuntimeConfig() const;
    SpatialDiTWeightLoadReport ActiveWeightLoadReport() const;

    torch::Tensor Infer(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {});

    std::tuple<torch::Tensor, torch::Tensor> InferWithMemory(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mem = {});

    // Both architecture families expose a clean endpoint prediction here.
    // Legacy v1 velocity-head output is converted at this model boundary.
    torch::Tensor PredictClean(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mixStyle = {},
        const torch::Tensor& amplitudeGain = {},
        const torch::Tensor& mem = {});

    std::tuple<torch::Tensor, torch::Tensor> PredictCleanWithMemory(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mixStyle = {},
        const torch::Tensor& amplitudeGain = {},
        const torch::Tensor& mem = {});

    torch::Tensor InitMemory(
        int64_t batchSize,
        torch::Dtype dtype = torch::kFloat32) const;

  private:
    struct ActiveModelState
    {
        std::filesystem::path bundleRoot;
        std::string canonicalDevice;
        torch::Device device;
        torch::Dtype computeDType = torch::kFloat32;
        SpatialBundleRuntimeConfig runtimeConfig;
        SpatialDiTWeightLoadReport weightLoadReport;
        SpatialDiT legacyModel{nullptr};
        WaveformSpatialDiT waveformModel{nullptr};
    };

    static std::filesystem::path CanonicalizeExistingPath(
        const std::filesystem::path& path,
        const char* description);
    SpatialDiTActiveModelInfo MakeInfoLocked() const;
    ActiveModelState& RequireActiveModelLocked();
    const ActiveModelState& RequireActiveModelLocked() const;

    mutable std::mutex mutex_;
    std::optional<ActiveModelState> activeModel_;
};

} // namespace s2s::model
