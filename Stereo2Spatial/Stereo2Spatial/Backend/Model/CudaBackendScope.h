#pragma once

#include "Backend/Model/TorchDevice.h"

#include <ATen/Context.h>

#include <optional>
#include <string>

namespace s2s::model
{

enum class CudaBackendPolicy
{
    kPythonDefault,
    kDeterministicParity,
};

class ScopedCudaBackendPolicy
{
  public:
    ScopedCudaBackendPolicy(const torch::Device& device, const CudaBackendPolicy policy)
        : active_(device.is_cuda() && policy == CudaBackendPolicy::kDeterministicParity)
    {
        if (!active_)
        {
            return;
        }

        auto& context = at::globalContext();
        user_enabled_cudnn_ = context.userEnabledCuDNN();
        benchmark_cudnn_ = context.benchmarkCuDNN();
        deterministic_cudnn_ = context.deterministicCuDNN();
        deterministic_algorithms_ = context.deterministicAlgorithms();
        deterministic_warn_only_ = context.deterministicAlgorithmsWarnOnly();
        flash_sdp_ = context.userEnabledFlashSDP();
        mem_efficient_sdp_ = context.userEnabledMemEfficientSDP();
        math_sdp_ = context.userEnabledMathSDP();
        cudnn_sdp_ = context.userEnabledCuDNNSDP();
        allow_reduced_math_sdp_ = context.allowFP16BF16ReductionMathSDP();

        no_tf32_guard_.emplace();
        context.setUserEnabledCuDNN(false);
        context.setBenchmarkCuDNN(false);
        context.setDeterministicCuDNN(true);
        context.setDeterministicAlgorithms(true, false);
        context.setSDPUseFlash(false);
        context.setSDPUseMemEfficient(false);
        context.setSDPUseMath(true);
        context.setSDPUseCuDNN(false);
        context.setAllowFP16BF16ReductionMathSDP(false);
    }

    ScopedCudaBackendPolicy(const ScopedCudaBackendPolicy&) = delete;
    ScopedCudaBackendPolicy& operator=(const ScopedCudaBackendPolicy&) = delete;
    ScopedCudaBackendPolicy(ScopedCudaBackendPolicy&&) = delete;
    ScopedCudaBackendPolicy& operator=(ScopedCudaBackendPolicy&&) = delete;

    ~ScopedCudaBackendPolicy()
    {
        if (!active_)
        {
            return;
        }

        auto& context = at::globalContext();
        context.setUserEnabledCuDNN(*user_enabled_cudnn_);
        context.setBenchmarkCuDNN(*benchmark_cudnn_);
        context.setDeterministicCuDNN(*deterministic_cudnn_);
        context.setDeterministicAlgorithms(
            *deterministic_algorithms_,
            *deterministic_warn_only_);
        context.setSDPUseFlash(*flash_sdp_);
        context.setSDPUseMemEfficient(*mem_efficient_sdp_);
        context.setSDPUseMath(*math_sdp_);
        context.setSDPUseCuDNN(*cudnn_sdp_);
        context.setAllowFP16BF16ReductionMathSDP(*allow_reduced_math_sdp_);
    }

  private:
    bool active_ = false;
    std::optional<bool> user_enabled_cudnn_;
    std::optional<bool> benchmark_cudnn_;
    std::optional<bool> deterministic_cudnn_;
    std::optional<bool> deterministic_algorithms_;
    std::optional<bool> deterministic_warn_only_;
    std::optional<bool> flash_sdp_;
    std::optional<bool> mem_efficient_sdp_;
    std::optional<bool> math_sdp_;
    std::optional<bool> cudnn_sdp_;
    std::optional<bool> allow_reduced_math_sdp_;
    std::optional<at::NoTF32Guard> no_tf32_guard_;
};

inline ScopedCudaBackendPolicy makeScopedCudaBackendPolicy(
    const std::string& devicePreference,
    const CudaBackendPolicy policy)
{
    const auto canonicalDevice = CanonicalizeDevicePreference(devicePreference);
    return ScopedCudaBackendPolicy(BuildTorchDevice(canonicalDevice), policy);
}

} // namespace s2s::model
