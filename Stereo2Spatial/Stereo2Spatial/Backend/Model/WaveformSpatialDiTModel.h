#pragma once

#include <torch/torch.h>

#include <tuple>

#include "Backend/Model/SpatialDiTConfig.h"
#include "Backend/Model/SpatialDiTModel.h"

namespace s2s::model
{

struct WaveformRotaryEmbedding
{
    torch::Tensor cosine;
    torch::Tensor sine;

    [[nodiscard]] bool Defined() const noexcept
    {
        return cosine.defined() && sine.defined();
    }
};

WaveformRotaryEmbedding BuildWaveformRotaryEmbedding1d(
    const torch::Tensor& positions,
    int64_t dim,
    double maxPeriod = 10000.0);

torch::Tensor ApplyWaveformRotaryEmbedding(
    const torch::Tensor& input,
    const WaveformRotaryEmbedding& rotaryEmbedding);

struct WaveformRotaryAttentionImpl : torch::nn::Module
{
    WaveformRotaryAttentionImpl(
        int64_t hiddenDim,
        int64_t numHeads,
        double dropout);

    std::tuple<torch::Tensor, torch::Tensor> ProjectKeyValue(
        const torch::Tensor& key,
        const torch::Tensor& value,
        const WaveformRotaryEmbedding& keyRotaryEmbedding = {});

    torch::Tensor forward(
        const torch::Tensor& query,
        const torch::Tensor& key,
        const torch::Tensor& value,
        const torch::Tensor& keyPaddingMask = {},
        const WaveformRotaryEmbedding& queryRotaryEmbedding = {},
        const WaveformRotaryEmbedding& keyRotaryEmbedding = {});

    int64_t hiddenDim_ = 0;
    int64_t numHeads_ = 0;
    int64_t headDim_ = 0;
    double dropout_ = 0.0;
    torch::nn::Linear qProj{nullptr};
    torch::nn::Linear kProj{nullptr};
    torch::nn::Linear vProj{nullptr};
    torch::nn::Linear outProj{nullptr};
    RMSNorm qNorm{nullptr};
    RMSNorm kNorm{nullptr};

  private:
    torch::Tensor SplitHeads(const torch::Tensor& input) const;
    torch::Tensor MergeHeads(const torch::Tensor& input) const;
};

TORCH_MODULE(WaveformRotaryAttention);

struct WaveformDiTTransformerBlockImpl : torch::nn::Module
{
    WaveformDiTTransformerBlockImpl(
        int64_t hiddenDim,
        int64_t numHeads,
        double mlpRatio,
        double dropout);

    torch::Tensor forward(
        const torch::Tensor& xTokens,
        const torch::Tensor& condTokens,
        const torch::Tensor& timeContext,
        const torch::Tensor& padMaskX = {},
        const torch::Tensor& padMaskCond = {},
        const torch::Tensor& keepMaskX = {},
        const WaveformRotaryEmbedding& ropeX = {},
        const WaveformRotaryEmbedding& ropeCond = {});

    RMSNorm norm1{nullptr};
    WaveformRotaryAttention selfAttn{nullptr};
    torch::nn::Dropout dropout1{nullptr};
    RMSNorm norm2{nullptr};
    WaveformRotaryAttention crossAttn{nullptr};
    torch::nn::Dropout dropout2{nullptr};
    RMSNorm norm3{nullptr};
    torch::nn::Sequential mlp{nullptr};
    torch::nn::Linear timeMod{nullptr};
    torch::nn::Linear condMod{nullptr};
    RMSNorm condKvNorm{nullptr};
};

TORCH_MODULE(WaveformDiTTransformerBlock);

struct WaveformDiTRefinementBlockImpl : torch::nn::Module
{
    WaveformDiTRefinementBlockImpl(
        int64_t semanticDim,
        int64_t waveformHiddenDim,
        int64_t numMicroTokens,
        int64_t numHeads,
        double mlpRatio,
        double dropout);

    torch::Tensor forward(
        const torch::Tensor& waveformTokens,
        const torch::Tensor& semanticTokens,
        const torch::Tensor& condWaveformTokens = {},
        const torch::Tensor& memoryTokens = {},
        const torch::Tensor& positionalEmbedding = {},
        const torch::Tensor& padMask = {},
        const torch::Tensor& keepMask = {},
        const WaveformRotaryEmbedding& ropeSelf = {},
        const WaveformRotaryEmbedding& ropeFrames = {});

    int64_t semanticDim_ = 0;
    int64_t waveformHiddenDim_ = 0;
    int64_t numMicroTokens_ = 0;
    torch::nn::Linear semanticMod{nullptr};
    torch::nn::Linear condMod{nullptr};
    RMSNorm semanticNorm{nullptr};
    RMSNorm normAttn{nullptr};
    RMSNorm condNormAttn{nullptr};
    RMSNorm condNormMod{nullptr};
    torch::nn::Linear compact{nullptr};
    torch::nn::Linear condCompact{nullptr};
    RMSNorm compactNorm{nullptr};
    RMSNorm crossQNorm{nullptr};
    RMSNorm condKvNorm{nullptr};
    WaveformRotaryAttention selfAttn{nullptr};
    torch::nn::Dropout dropoutAttn{nullptr};
    WaveformRotaryAttention crossAttn{nullptr};
    torch::nn::Dropout dropoutCross{nullptr};
    torch::nn::Linear expand{nullptr};
    RMSNorm normMlp{nullptr};
    torch::nn::Sequential mlp{nullptr};
};

TORCH_MODULE(WaveformDiTRefinementBlock);

struct WaveformFinalOutputBlockImpl : torch::nn::Module
{
    WaveformFinalOutputBlockImpl(
        int64_t hiddenDim,
        int64_t outputDim,
        int64_t kernelSize,
        bool zeroInitialize);

    torch::Tensor forward(
        const torch::Tensor& tokens,
        const torch::Tensor& conditioning);

    int64_t hiddenDim_ = 0;
    int64_t outputDim_ = 0;
    int64_t kernelSize_ = 0;
    RMSNorm contextNorm{nullptr};
    torch::nn::Sequential adaLnModulation{nullptr};
    RMSNorm norm{nullptr};
    torch::nn::Conv1d conv{nullptr};
};

TORCH_MODULE(WaveformFinalOutputBlock);

struct WaveformSpatialDiTImpl : torch::nn::Module
{
    explicit WaveformSpatialDiTImpl(const SpatialDiTConfig& config);

    torch::Tensor InitMemory(
        int64_t batchSize,
        const torch::Device& device,
        torch::Dtype dtype) const;

    torch::Tensor forward(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mixStyle = {},
        const torch::Tensor& mixStyleMask = {},
        const torch::Tensor& amplitudeGain = {},
        const torch::Tensor& mem = {});

    std::tuple<torch::Tensor, torch::Tensor> ForwardWithMemory(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask = {},
        const torch::Tensor& mixStyle = {},
        const torch::Tensor& mixStyleMask = {},
        const torch::Tensor& amplitudeGain = {},
        const torch::Tensor& mem = {});

    [[nodiscard]] const SpatialDiTConfig& Config() const noexcept
    {
        return config_;
    }

    SpatialDiTConfig config_;
    torch::nn::Linear targetIn{nullptr};
    torch::nn::Linear condIn{nullptr};
    torch::nn::Sequential timeMlp{nullptr};
    torch::nn::Sequential mixStyleMlp{nullptr};
    torch::nn::Sequential amplitudeGainMlp{nullptr};
    torch::nn::ModuleList blocks;
    WaveformFinalOutputBlock finalOutput{nullptr};
    torch::nn::Linear waveformIn{nullptr};
    torch::nn::Linear waveformCondIn{nullptr};
    torch::nn::ModuleList waveformBlocks;
    RMSNorm waveformNorm{nullptr};
    torch::nn::Linear waveformOut{nullptr};
    torch::Tensor memInit;

  private:
    std::tuple<torch::Tensor, torch::Tensor> ForwardImpl(
        const torch::Tensor& zt,
        const torch::Tensor& t,
        const torch::Tensor& zCond,
        const torch::Tensor& validMask,
        const torch::Tensor& mixStyle,
        const torch::Tensor& mixStyleMask,
        const torch::Tensor& amplitudeGain,
        const torch::Tensor& mem);

    torch::Tensor AsBatchTimesteps(const torch::Tensor& t, int64_t batchSize) const;
    std::tuple<WaveformRotaryEmbedding, WaveformRotaryEmbedding> RotaryEmbeddings(
        int64_t numFrames,
        int64_t memoryTokens,
        int64_t headDim,
        const torch::Device& device) const;
    torch::Tensor RefineWaveform(
        const torch::Tensor& zt,
        const torch::Tensor& zCond,
        const torch::Tensor& semanticTokens,
        const torch::Tensor& timeContext,
        const torch::Tensor& memoryTokens,
        const torch::Tensor& positionalEmbedding,
        const torch::Tensor& coarseTokens,
        const torch::Tensor& framePadMask,
        const torch::Tensor& frameKeepMask,
        const WaveformRotaryEmbedding& ropeSelf,
        const WaveformRotaryEmbedding& ropeFrames);
};

TORCH_MODULE(WaveformSpatialDiT);

} // namespace s2s::model
