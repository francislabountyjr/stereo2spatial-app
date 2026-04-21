#include "Backend/Model/EarVaeModelManager.h"

#include <stdexcept>

#include "Backend/Model/TorchDevice.h"

namespace s2s::model
{

std::filesystem::path EarVaeModelManager::CanonicalizeExistingPath(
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

EarVaeActiveModelInfo EarVaeModelManager::MakeInfoLocked() const
{
    EarVaeActiveModelInfo info;
    if (!activeModel_.has_value())
    {
        return info;
    }

    info.loaded = true;
    info.bundleRoot = activeModel_->bundleRoot;
    info.vaeConfigPath = activeModel_->runtimeConfig.vaeConfigPath;
    info.vaeWeightsPath = activeModel_->runtimeConfig.vaeWeightsPath;
    info.canonicalDevice = activeModel_->canonicalDevice;
    info.computeDType = TorchDTypeName(activeModel_->computeDType);
    return info;
}

EarVaeModelManager::ActiveModelState& EarVaeModelManager::RequireActiveModelLocked()
{
    if (!activeModel_.has_value())
    {
        throw std::runtime_error("No active EAR-VAE model is loaded");
    }
    return *activeModel_;
}

const EarVaeModelManager::ActiveModelState& EarVaeModelManager::RequireActiveModelLocked() const
{
    if (!activeModel_.has_value())
    {
        throw std::runtime_error("No active EAR-VAE model is loaded");
    }
    return *activeModel_;
}

EarVaeLoadResult EarVaeModelManager::LoadModel(
    const std::filesystem::path& bundlePath,
    const std::string& devicePreference,
    const bool strictWeights,
    const ModelComputeProfile computeProfile)
{
    const auto canonicalBundlePath = CanonicalizeExistingPath(bundlePath, "Bundle");
    auto runtimeConfig = LoadEarVaeRuntimeConfig(canonicalBundlePath.string());
    const ModelComputePolicy computePolicy =
        ResolveModelComputePolicy(devicePreference, computeProfile);

    const WeightsOnlyStateDict stateDict = LoadEarVaeStateDict(runtimeConfig.vaeWeightsPath);
    const bool checkpointHasTransformer = EarVaeCheckpointHasTransformer(stateDict);
    if (runtimeConfig.model.transformerConfigured && !checkpointHasTransformer)
    {
        runtimeConfig.model.transformerEnabled = false;
    }
    if (runtimeConfig.model.transformerEnabled)
    {
        throw std::runtime_error(
            "Transformer-backed EAR-VAE checkpoints are not supported in the native runtime yet.");
    }

    std::lock_guard<std::mutex> lock(mutex_);

    const bool sameActiveModel =
        activeModel_.has_value() &&
        activeModel_->bundleRoot == std::filesystem::path(runtimeConfig.bundleRoot) &&
        activeModel_->canonicalDevice == computePolicy.canonicalDevice &&
        activeModel_->computeDType == computePolicy.earVaeDType;

    if (sameActiveModel)
    {
        EarVaeLoadResult result;
        result.info = MakeInfoLocked();
        result.info.reusedSession = true;
        result.runtimeConfig = activeModel_->runtimeConfig;
        result.weightLoadReport = activeModel_->weightLoadReport;
        return result;
    }

    EarVae model(runtimeConfig.model);
    model->to(computePolicy.device, computePolicy.earVaeDType);
    model->eval();

    const EarVaeWeightLoadReport loadReport =
        LoadEarVaeWeights(model, stateDict, strictWeights);

    activeModel_ = ActiveModelState{
        .bundleRoot = std::filesystem::path(runtimeConfig.bundleRoot),
        .canonicalDevice = computePolicy.canonicalDevice,
        .device = computePolicy.device,
        .computeDType = computePolicy.earVaeDType,
        .runtimeConfig = runtimeConfig,
        .weightLoadReport = loadReport,
        .model = model,
    };

    EarVaeLoadResult result;
    result.info = MakeInfoLocked();
    result.runtimeConfig = activeModel_->runtimeConfig;
    result.weightLoadReport = activeModel_->weightLoadReport;
    return result;
}

EarVaeActiveModelInfo EarVaeModelManager::UnloadActiveModel()
{
    std::lock_guard<std::mutex> lock(mutex_);
    activeModel_.reset();
    return MakeInfoLocked();
}

EarVaeActiveModelInfo EarVaeModelManager::ActiveModelInfo() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return MakeInfoLocked();
}

EarVaeRuntimeConfig EarVaeModelManager::ActiveRuntimeConfig() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return RequireActiveModelLocked().runtimeConfig;
}

EarVaeWeightLoadReport EarVaeModelManager::ActiveWeightLoadReport() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return RequireActiveModelLocked().weightLoadReport;
}

torch::Tensor EarVaeModelManager::Encode(const torch::Tensor& audio, const bool useSample)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto& activeModel = RequireActiveModelLocked();
    torch::InferenceMode guard;
    return activeModel.model->Encode(
        audio.to(activeModel.device, activeModel.computeDType),
        useSample);
}

torch::Tensor EarVaeModelManager::Decode(const torch::Tensor& latents)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto& activeModel = RequireActiveModelLocked();
    torch::InferenceMode guard;
    return activeModel.model->Decode(latents.to(activeModel.device, activeModel.computeDType));
}

} // namespace s2s::model
