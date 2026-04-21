#pragma once

#include <torch/torch.h>

#include <tuple>

#include "Backend/Model/SpatialDiTConfig.h"

namespace s2s::model
{

torch::Tensor TimestepEmbedding(
    const torch::Tensor& timesteps,
    int64_t dim,
    double maxPeriod = 10000.0);

torch::Tensor PositionalEmbedding1d(
    int64_t length,
    int64_t dim,
    const torch::Device& device,
    double maxPeriod = 10000.0);

struct RMSNormImpl : torch::nn::Module
{
    explicit RMSNormImpl(int64_t dim, double eps = 1e-6);

    torch::Tensor forward(const torch::Tensor& x);

    double eps_ = 1e-6;
    torch::Tensor weight;
};

TORCH_MODULE(RMSNorm);

struct TransformerBlockImpl : torch::nn::Module
{
    TransformerBlockImpl(
        int64_t hiddenDim,
        int64_t numHeads,
        double mlpRatio);

    torch::Tensor forward(
        const torch::Tensor& xTokens,
        const torch::Tensor& condTokens,
        const torch::Tensor& timeContext,
        const torch::Tensor& padMaskX = {},
        const torch::Tensor& padMaskCond = {},
        const torch::Tensor& keepMaskX = {});

    RMSNorm norm1{nullptr};
    torch::nn::MultiheadAttention selfAttn{nullptr};
    RMSNorm norm2{nullptr};
    torch::nn::MultiheadAttention crossAttn{nullptr};
    RMSNorm norm3{nullptr};
    torch::nn::Sequential mlp{nullptr};
    torch::nn::Linear timeMod{nullptr};
    torch::nn::Linear condMod{nullptr};
    RMSNorm condKvNorm{nullptr};
};

TORCH_MODULE(TransformerBlock);

struct SpatialDiTImpl : torch::nn::Module
{
    explicit SpatialDiTImpl(const SpatialDiTConfig& config);

    torch::Tensor InitMemory(
        int64_t batchSize,
        const torch::Device& device,
        torch::Dtype dtype) const;

    torch::Tensor forward(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mem = {});

    std::tuple<torch::Tensor, torch::Tensor> ForwardWithMemory(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mem = {});

    SpatialDiTConfig config_;
    torch::nn::Linear targetIn{nullptr};
    torch::nn::Linear condIn{nullptr};
    torch::nn::Sequential timeMlp{nullptr};
    torch::nn::ModuleList blocks;
    RMSNorm finalNorm{nullptr};
    torch::nn::Linear finalProj{nullptr};
    torch::Tensor memInit;

  private:
    std::tuple<torch::Tensor, torch::Tensor> ForwardImpl(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask,
        const torch::Tensor& mem);

    torch::Tensor AsBatchTimesteps(const torch::Tensor& t, int64_t batchSize) const;
};

TORCH_MODULE(SpatialDiT);

} // namespace s2s::model
