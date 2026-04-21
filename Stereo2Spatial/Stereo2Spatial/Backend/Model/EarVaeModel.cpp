#include "Backend/Model/EarVaeModel.h"

#include <ATen/ops/_weight_norm.h>
#include <ATen/ops/conv1d.h>
#include <ATen/ops/conv_transpose1d.h>

#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace s2s::model
{
namespace
{

constexpr double kNoDivByZero = 1e-9;
constexpr double kSampleEps = 1e-6;

void RequireUnsupportedFalse(const bool value, const char* label)
{
    if (value)
    {
        throw std::runtime_error(std::string(label) + " is not implemented in the native EAR-VAE runtime");
    }
}

void AppendActivation(
    torch::nn::Sequential& layers,
    const bool useSnake,
    const bool antialiasActivation,
    const int64_t channels)
{
    RequireUnsupportedFalse(antialiasActivation, "antialias_activation");
    if (useSnake)
    {
        layers->push_back(SnakeBeta(channels));
        return;
    }
    layers->push_back(torch::nn::ELU());
}

torch::Tensor ApplySnakeBeta(
    const torch::Tensor& x,
    const torch::Tensor& alpha,
    const torch::Tensor& beta,
    const bool alphaLogscale)
{
    torch::Tensor alphaView = alpha.unsqueeze(0).unsqueeze(-1);
    torch::Tensor betaView = beta.unsqueeze(0).unsqueeze(-1);
    if (alphaLogscale)
    {
        alphaView = torch::exp(alphaView);
        betaView = torch::exp(betaView);
    }

    return x +
           (1.0 / (betaView + kNoDivByZero)) *
               torch::pow(torch::sin(x * alphaView), 2.0);
}

int64_t CeilDiv(const int64_t numerator, const int64_t denominator)
{
    return (numerator + denominator - 1) / denominator;
}

std::vector<int64_t> PrependBaseMultiplier(const std::vector<int64_t>& cMults)
{
    std::vector<int64_t> values;
    values.reserve(cMults.size() + 1);
    values.push_back(1);
    values.insert(values.end(), cMults.begin(), cMults.end());
    return values;
}

void RequireStrideCount(
    const std::vector<int64_t>& cMults,
    const std::vector<int64_t>& strides,
    const char* label)
{
    if (cMults.size() != strides.size())
    {
        throw std::runtime_error(
            std::string(label) + " requires c_mults and strides to have the same length");
    }
}

} // namespace

SnakeBetaImpl::SnakeBetaImpl(
    const int64_t inFeatures,
    const double alphaValue,
    const bool alphaTrainable,
    const bool alphaLogscale)
    : inFeatures_(inFeatures), alphaLogscale_(alphaLogscale)
{
    const auto options = torch::TensorOptions().dtype(torch::kFloat32);
    if (alphaLogscale_)
    {
        alpha = register_parameter("alpha", torch::zeros({inFeatures_}, options) * alphaValue);
        beta = register_parameter("beta", torch::zeros({inFeatures_}, options) * alphaValue);
    }
    else
    {
        alpha = register_parameter("alpha", torch::ones({inFeatures_}, options) * alphaValue);
        beta = register_parameter("beta", torch::ones({inFeatures_}, options) * alphaValue);
    }

    alpha.set_requires_grad(alphaTrainable);
    beta.set_requires_grad(alphaTrainable);
}

torch::Tensor SnakeBetaImpl::forward(const torch::Tensor& x)
{
    return ApplySnakeBeta(x, alpha, beta, alphaLogscale_);
}

WeightNormConv1dImpl::WeightNormConv1dImpl(
    const int64_t inChannels,
    const int64_t outChannels,
    const int64_t kernelSize,
    const int64_t stride,
    const int64_t padding,
    const int64_t dilation,
    const bool withBias,
    const int64_t groups)
    : stride_(stride), padding_(padding), dilation_(dilation), groups_(groups)
{
    if (inChannels <= 0 || outChannels <= 0 || kernelSize <= 0 || groups_ <= 0)
    {
        throw std::runtime_error("WeightNormConv1d received invalid dimensions");
    }
    if (inChannels % groups_ != 0)
    {
        throw std::runtime_error("WeightNormConv1d in_channels must be divisible by groups");
    }

    const auto options = torch::TensorOptions().dtype(torch::kFloat32);
    weight_g = register_parameter("weight_g", torch::ones({outChannels, 1, 1}, options));
    weight_v = register_parameter(
        "weight_v",
        torch::zeros({outChannels, inChannels / groups_, kernelSize}, options));
    if (withBias)
    {
        bias = register_parameter("bias", torch::zeros({outChannels}, options));
    }
}

torch::Tensor WeightNormConv1dImpl::forward(const torch::Tensor& x)
{
    const torch::Tensor weight = at::_weight_norm(weight_v, weight_g, 0);
    return at::conv1d(
        x,
        weight,
        bias.defined() ? bias : torch::Tensor(),
        {stride_},
        {padding_},
        {dilation_},
        groups_);
}

WeightNormConvTranspose1dImpl::WeightNormConvTranspose1dImpl(
    const int64_t inChannels,
    const int64_t outChannels,
    const int64_t kernelSize,
    const int64_t stride,
    const int64_t padding,
    const bool withBias,
    const int64_t groups)
    : stride_(stride), padding_(padding), groups_(groups)
{
    if (inChannels <= 0 || outChannels <= 0 || kernelSize <= 0 || groups_ <= 0)
    {
        throw std::runtime_error("WeightNormConvTranspose1d received invalid dimensions");
    }
    if (outChannels % groups_ != 0)
    {
        throw std::runtime_error("WeightNormConvTranspose1d out_channels must be divisible by groups");
    }

    const auto options = torch::TensorOptions().dtype(torch::kFloat32);
    weight_g = register_parameter("weight_g", torch::ones({inChannels, 1, 1}, options));
    weight_v = register_parameter(
        "weight_v",
        torch::zeros({inChannels, outChannels / groups_, kernelSize}, options));
    if (withBias)
    {
        bias = register_parameter("bias", torch::zeros({outChannels}, options));
    }
}

torch::Tensor WeightNormConvTranspose1dImpl::forward(const torch::Tensor& x)
{
    const torch::Tensor weight = at::_weight_norm(weight_v, weight_g, 0);
    return at::conv_transpose1d(
        x,
        weight,
        bias.defined() ? bias : torch::Tensor(),
        {stride_},
        {padding_},
        {0},
        groups_,
        {1});
}

ResidualUnitImpl::ResidualUnitImpl(
    const int64_t inChannels,
    const int64_t outChannels,
    const int64_t dilation,
    const bool useSnake,
    const bool antialiasActivation,
    const bool withBias)
{
    layers = register_module("layers", torch::nn::Sequential());

    AppendActivation(layers, useSnake, antialiasActivation, outChannels);
    layers->push_back(WeightNormConv1d(
        inChannels,
        outChannels,
        7,
        1,
        (dilation * (7 - 1)) / 2,
        dilation,
        withBias));
    AppendActivation(layers, useSnake, antialiasActivation, outChannels);
    layers->push_back(WeightNormConv1d(
        outChannels,
        outChannels,
        1,
        1,
        0,
        1,
        withBias));
}

torch::Tensor ResidualUnitImpl::forward(const torch::Tensor& x)
{
    return x + layers->forward(x);
}

EncoderBlockImpl::EncoderBlockImpl(
    const int64_t inChannels,
    const int64_t outChannels,
    const int64_t stride,
    const bool useSnake,
    const bool antialiasActivation,
    const bool withBias)
{
    layers = register_module("layers", torch::nn::Sequential());
    layers->push_back(ResidualUnit(inChannels, inChannels, 1, useSnake, false, withBias));
    layers->push_back(ResidualUnit(inChannels, inChannels, 3, useSnake, false, withBias));
    layers->push_back(ResidualUnit(inChannels, inChannels, 9, useSnake, false, withBias));
    AppendActivation(layers, useSnake, antialiasActivation, inChannels);
    layers->push_back(WeightNormConv1d(
        inChannels,
        outChannels,
        2 * stride,
        stride,
        CeilDiv(stride, 2),
        1,
        withBias));
}

torch::Tensor EncoderBlockImpl::forward(const torch::Tensor& x)
{
    return layers->forward(x);
}

DecoderBlockImpl::DecoderBlockImpl(
    const int64_t inChannels,
    const int64_t outChannels,
    const int64_t stride,
    const bool useSnake,
    const bool antialiasActivation,
    const bool useNearestUpsample,
    const bool withBias)
{
    RequireUnsupportedFalse(useNearestUpsample, "use_nearest_upsample");
    layers = register_module("layers", torch::nn::Sequential());
    AppendActivation(layers, useSnake, antialiasActivation, inChannels);
    layers->push_back(WeightNormConvTranspose1d(
        inChannels,
        outChannels,
        2 * stride,
        stride,
        CeilDiv(stride, 2),
        withBias));
    layers->push_back(ResidualUnit(outChannels, outChannels, 1, useSnake, false, withBias));
    layers->push_back(ResidualUnit(outChannels, outChannels, 3, useSnake, false, withBias));
    layers->push_back(ResidualUnit(outChannels, outChannels, 9, useSnake, false, withBias));
}

torch::Tensor DecoderBlockImpl::forward(const torch::Tensor& x)
{
    return layers->forward(x);
}

OobleckEncoderImpl::OobleckEncoderImpl(const EarVaeEncoderConfig& config) : config_(config)
{
    RequireStrideCount(config_.cMults, config_.strides, "OobleckEncoder");

    const auto cMults = PrependBaseMultiplier(config_.cMults);
    layers = register_module("layers", torch::nn::Sequential());
    layers->push_back(WeightNormConv1d(
        config_.inChannels,
        cMults[0] * config_.channels,
        7,
        1,
        3,
        1,
        config_.bias));

    for (std::size_t index = 0; index + 1 < cMults.size(); ++index)
    {
        layers->push_back(EncoderBlock(
            cMults[index] * config_.channels,
            cMults[index + 1] * config_.channels,
            config_.strides[index],
            config_.useSnake,
            false,
            config_.bias));
    }

    AppendActivation(
        layers,
        config_.useSnake,
        config_.antialiasActivation,
        cMults.back() * config_.channels);
    layers->push_back(WeightNormConv1d(
        cMults.back() * config_.channels,
        config_.latentDim,
        3,
        1,
        1,
        1,
        config_.bias));
}

torch::Tensor OobleckEncoderImpl::forward(const torch::Tensor& x)
{
    return layers->forward(x);
}

OobleckDecoderImpl::OobleckDecoderImpl(const EarVaeDecoderConfig& config) : config_(config)
{
    RequireStrideCount(config_.cMults, config_.strides, "OobleckDecoder");

    const auto cMults = PrependBaseMultiplier(config_.cMults);
    layers = register_module("layers", torch::nn::Sequential());
    layers->push_back(WeightNormConv1d(
        config_.latentDim,
        cMults.back() * config_.channels,
        7,
        1,
        3,
        1,
        config_.bias));

    for (std::size_t index = cMults.size() - 1; index > 0; --index)
    {
        layers->push_back(DecoderBlock(
            cMults[index] * config_.channels,
            cMults[index - 1] * config_.channels,
            config_.strides[index - 1],
            config_.useSnake,
            config_.antialiasActivation,
            config_.useNearestUpsample,
            config_.bias));
    }

    AppendActivation(
        layers,
        config_.useSnake,
        config_.antialiasActivation,
        cMults.front() * config_.channels);
    layers->push_back(WeightNormConv1d(
        cMults.front() * config_.channels,
        config_.outChannels,
        7,
        1,
        3,
        1,
        false));
    if (config_.finalTanh)
    {
        layers->push_back(torch::nn::Tanh());
    }
    else
    {
        layers->push_back(torch::nn::Identity());
    }
}

torch::Tensor OobleckDecoderImpl::forward(const torch::Tensor& x)
{
    return layers->forward(x);
}

EarVaeImpl::EarVaeImpl(const EarVaeModelConfig& config) : config_(config)
{
    if (config_.transformerEnabled)
    {
        throw std::runtime_error("EAR-VAE transformer path is not implemented in the native runtime");
    }
    encoder = register_module("encoder", OobleckEncoder(config_.encoder));
    decoder = register_module("decoder", OobleckDecoder(config_.decoder));
}

std::tuple<torch::Tensor, torch::Tensor> EarVaeImpl::forward(const torch::Tensor& audio)
{
    const torch::Tensor status = encoder->forward(audio);
    const std::vector<torch::Tensor> chunks = status.chunk(2, 1);
    torch::Tensor mean = chunks.at(0);
    torch::Tensor scale = chunks.at(1);
    torch::Tensor stdev = torch::softplus(scale);
    torch::Tensor var = stdev * stdev + kSampleEps;
    torch::Tensor logvar = torch::log(var);
    torch::Tensor latents = torch::randn_like(mean) * stdev + mean;
    torch::Tensor kl = (mean * mean + var - logvar - 1).sum(1).mean();
    return {decoder->forward(latents), kl};
}

torch::Tensor EarVaeImpl::EncodeStatus(const torch::Tensor& audio)
{
    return encoder->forward(audio);
}

std::tuple<torch::Tensor, torch::Tensor> EarVaeImpl::EncodeMeanScale(const torch::Tensor& audio)
{
    const torch::Tensor status = EncodeStatus(audio);
    const std::vector<torch::Tensor> chunks = status.chunk(2, 1);
    return {chunks.at(0), chunks.at(1)};
}

torch::Tensor EarVaeImpl::Encode(const torch::Tensor& audio, const bool useSample)
{
    torch::Tensor mean;
    torch::Tensor scale;
    std::tie(mean, scale) = EncodeMeanScale(audio);
    if (!useSample)
    {
        return mean;
    }

    const torch::Tensor stdev = torch::softplus(scale);
    return torch::randn_like(mean) * stdev + mean;
}

torch::Tensor EarVaeImpl::Decode(const torch::Tensor& latents)
{
    return decoder->forward(latents);
}

} // namespace s2s::model
