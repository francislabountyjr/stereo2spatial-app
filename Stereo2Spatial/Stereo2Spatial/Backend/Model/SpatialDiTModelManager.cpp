#include "Backend/Model/SpatialDiTModelManager.h"

#include "Backend/Model/TorchDevice.h"

#include <stdexcept>
#include <utility>

namespace s2s::model
{

std::filesystem::path SpatialDiTModelManager::CanonicalizeExistingPath(
    const std::filesystem::path& path,
    const char* description)
{
    if (path.empty())
    {
        throw std::runtime_error(std::string(description) + " path must not be empty");
    }
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error(
            std::string(description) + " path does not exist: " + path.string());
    }
    return std::filesystem::weakly_canonical(path);
}

SpatialDiTActiveModelInfo SpatialDiTModelManager::MakeInfoLocked() const
{
    SpatialDiTActiveModelInfo info;
    if (!activeModel_.has_value())
    {
        return info;
    }

    info.loaded = true;
    info.bundleRoot = activeModel_->bundleRoot;
    info.modelWeightsPath = activeModel_->runtimeConfig.modelWeightsPath;
    info.canonicalDevice = activeModel_->canonicalDevice;
    info.computeDType = TorchDTypeName(activeModel_->computeDType);
    return info;
}

SpatialDiTModelManager::ActiveModelState& SpatialDiTModelManager::RequireActiveModelLocked()
{
    if (!activeModel_.has_value())
    {
        throw std::runtime_error("No active SpatialDiT model is loaded");
    }
    return *activeModel_;
}

const SpatialDiTModelManager::ActiveModelState& SpatialDiTModelManager::RequireActiveModelLocked()
    const
{
    if (!activeModel_.has_value())
    {
        throw std::runtime_error("No active SpatialDiT model is loaded");
    }
    return *activeModel_;
}

SpatialDiTLoadResult SpatialDiTModelManager::LoadModel(
    const std::filesystem::path& bundlePath,
    const std::string& devicePreference,
    const bool strictWeights,
    const ModelComputeProfile computeProfile)
{
    const auto canonicalBundlePath = CanonicalizeExistingPath(bundlePath, "Bundle");
    const auto runtimeConfig = LoadSpatialBundleRuntimeConfig(canonicalBundlePath.string());
    const ModelComputePolicy computePolicy =
        ResolveModelComputePolicy(devicePreference, computeProfile);

    std::lock_guard<std::mutex> lock(mutex_);

    const bool sameActiveModel =
        activeModel_.has_value() &&
        activeModel_->bundleRoot == std::filesystem::path(runtimeConfig.bundleRoot) &&
        activeModel_->canonicalDevice == computePolicy.canonicalDevice &&
        activeModel_->computeDType == computePolicy.spatialDiTDType;

    if (sameActiveModel)
    {
        SpatialDiTLoadResult result;
        result.info = MakeInfoLocked();
        result.info.reusedSession = true;
        result.runtimeConfig = activeModel_->runtimeConfig;
        result.weightLoadReport = activeModel_->weightLoadReport;
        return result;
    }

    SpatialDiT model(runtimeConfig.model);
    model->to(computePolicy.device, computePolicy.spatialDiTDType);
    model->eval();

    const SpatialDiTWeightLoadReport loadReport =
        LoadSpatialDiTWeights(model, runtimeConfig.modelWeightsPath, strictWeights);

    activeModel_ = ActiveModelState{
        .bundleRoot = std::filesystem::path(runtimeConfig.bundleRoot),
        .canonicalDevice = computePolicy.canonicalDevice,
        .device = computePolicy.device,
        .computeDType = computePolicy.spatialDiTDType,
        .runtimeConfig = runtimeConfig,
        .weightLoadReport = loadReport,
        .model = model,
    };

    SpatialDiTLoadResult result;
    result.info = MakeInfoLocked();
    result.runtimeConfig = activeModel_->runtimeConfig;
    result.weightLoadReport = activeModel_->weightLoadReport;
    return result;
}

SpatialDiTActiveModelInfo SpatialDiTModelManager::UnloadActiveModel()
{
    std::lock_guard<std::mutex> lock(mutex_);
    activeModel_.reset();
    return MakeInfoLocked();
}

SpatialDiTActiveModelInfo SpatialDiTModelManager::ActiveModelInfo() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return MakeInfoLocked();
}

SpatialBundleRuntimeConfig SpatialDiTModelManager::ActiveRuntimeConfig() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return RequireActiveModelLocked().runtimeConfig;
}

SpatialDiTWeightLoadReport SpatialDiTModelManager::ActiveWeightLoadReport() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return RequireActiveModelLocked().weightLoadReport;
}

torch::Tensor SpatialDiTModelManager::Infer(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto& activeModel = RequireActiveModelLocked();
    torch::InferenceMode guard;
    return activeModel.model->forward(
        zt.to(activeModel.device, activeModel.computeDType),
        t.to(activeModel.device, activeModel.computeDType),
        zCond.to(activeModel.device, activeModel.computeDType),
        validMask.defined() ? validMask.to(activeModel.device, torch::kBool) : torch::Tensor());
}

std::tuple<torch::Tensor, torch::Tensor> SpatialDiTModelManager::InferWithMemory(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mem)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto& activeModel = RequireActiveModelLocked();
    torch::InferenceMode guard;
    return activeModel.model->ForwardWithMemory(
        zt.to(activeModel.device, activeModel.computeDType),
        t.to(activeModel.device, activeModel.computeDType),
        zCond.to(activeModel.device, activeModel.computeDType),
        validMask.defined() ? validMask.to(activeModel.device, torch::kBool) : torch::Tensor(),
        mem.defined() ? mem.to(activeModel.device, activeModel.computeDType) : torch::Tensor());
}

torch::Tensor SpatialDiTModelManager::InitMemory(
    const int64_t batchSize,
    const torch::Dtype dtype) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto& activeModel = RequireActiveModelLocked();
    return activeModel.model->InitMemory(batchSize, activeModel.device, dtype);
}

} // namespace s2s::model
