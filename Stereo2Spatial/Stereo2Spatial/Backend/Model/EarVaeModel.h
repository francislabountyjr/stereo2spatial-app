#pragma once

#include <cstdint>
#include <tuple>

#include <torch/torch.h>

#include "Backend/Model/EarVaeConfig.h"

namespace s2s::model
{

struct SnakeBetaImpl : torch::nn::Module
{
    explicit SnakeBetaImpl(
        int64_t inFeatures,
        double alpha = 1.0,
        bool alphaTrainable = true,
        bool alphaLogscale = true);

    torch::Tensor forward(const torch::Tensor& x);

    int64_t inFeatures_ = 0;
    bool alphaLogscale_ = true;
    torch::Tensor alpha;
    torch::Tensor beta;
};

TORCH_MODULE(SnakeBeta);

struct WeightNormConv1dImpl : torch::nn::Module
{
    WeightNormConv1dImpl(
        int64_t inChannels,
        int64_t outChannels,
        int64_t kernelSize,
        int64_t stride = 1,
        int64_t padding = 0,
        int64_t dilation = 1,
        bool bias = true,
        int64_t groups = 1);

    torch::Tensor forward(const torch::Tensor& x);

    int64_t stride_ = 1;
    int64_t padding_ = 0;
    int64_t dilation_ = 1;
    int64_t groups_ = 1;
    torch::Tensor weight_g;
    torch::Tensor weight_v;
    torch::Tensor bias;
};

TORCH_MODULE(WeightNormConv1d);

struct WeightNormConvTranspose1dImpl : torch::nn::Module
{
    WeightNormConvTranspose1dImpl(
        int64_t inChannels,
        int64_t outChannels,
        int64_t kernelSize,
        int64_t stride = 1,
        int64_t padding = 0,
        bool bias = true,
        int64_t groups = 1);

    torch::Tensor forward(const torch::Tensor& x);

    int64_t stride_ = 1;
    int64_t padding_ = 0;
    int64_t groups_ = 1;
    torch::Tensor weight_g;
    torch::Tensor weight_v;
    torch::Tensor bias;
};

TORCH_MODULE(WeightNormConvTranspose1d);

struct ResidualUnitImpl : torch::nn::Module
{
    ResidualUnitImpl(
        int64_t inChannels,
        int64_t outChannels,
        int64_t dilation,
        bool useSnake = false,
        bool antialiasActivation = false,
        bool bias = true);

    torch::Tensor forward(const torch::Tensor& x);

    torch::nn::Sequential layers{nullptr};
};

TORCH_MODULE(ResidualUnit);

struct EncoderBlockImpl : torch::nn::Module
{
    EncoderBlockImpl(
        int64_t inChannels,
        int64_t outChannels,
        int64_t stride,
        bool useSnake = false,
        bool antialiasActivation = false,
        bool bias = true);

    torch::Tensor forward(const torch::Tensor& x);

    torch::nn::Sequential layers{nullptr};
};

TORCH_MODULE(EncoderBlock);

struct DecoderBlockImpl : torch::nn::Module
{
    DecoderBlockImpl(
        int64_t inChannels,
        int64_t outChannels,
        int64_t stride,
        bool useSnake = false,
        bool antialiasActivation = false,
        bool useNearestUpsample = false,
        bool bias = true);

    torch::Tensor forward(const torch::Tensor& x);

    torch::nn::Sequential layers{nullptr};
};

TORCH_MODULE(DecoderBlock);

struct OobleckEncoderImpl : torch::nn::Module
{
    explicit OobleckEncoderImpl(const EarVaeEncoderConfig& config);

    torch::Tensor forward(const torch::Tensor& x);

    EarVaeEncoderConfig config_;
    torch::nn::Sequential layers{nullptr};
};

TORCH_MODULE(OobleckEncoder);

struct OobleckDecoderImpl : torch::nn::Module
{
    explicit OobleckDecoderImpl(const EarVaeDecoderConfig& config);

    torch::Tensor forward(const torch::Tensor& x);

    EarVaeDecoderConfig config_;
    torch::nn::Sequential layers{nullptr};
};

TORCH_MODULE(OobleckDecoder);

struct EarVaeImpl : torch::nn::Module
{
    explicit EarVaeImpl(const EarVaeModelConfig& config);

    std::tuple<torch::Tensor, torch::Tensor> forward(const torch::Tensor& audio);
    torch::Tensor EncodeStatus(const torch::Tensor& audio);
    std::tuple<torch::Tensor, torch::Tensor> EncodeMeanScale(const torch::Tensor& audio);
    torch::Tensor Encode(const torch::Tensor& audio, bool useSample = true);
    torch::Tensor Decode(const torch::Tensor& latents);

    EarVaeModelConfig config_;
    OobleckEncoder encoder{nullptr};
    OobleckDecoder decoder{nullptr};
};

TORCH_MODULE(EarVae);

} // namespace s2s::model
