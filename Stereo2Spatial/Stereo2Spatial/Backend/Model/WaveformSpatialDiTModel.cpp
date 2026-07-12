#include "Backend/Model/WaveformSpatialDiTModel.h"

#include <ATen/ops/scaled_dot_product_attention.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace s2s::model
{
namespace
{

torch::Tensor ApplyLinear(
    const torch::Tensor& input,
    const torch::nn::Linear& layer)
{
    return at::linear(input, layer->weight, layer->bias);
}

torch::Tensor RunContextMlp(
    const torch::nn::Sequential& mlp,
    const torch::Tensor& input)
{
    const auto linear1 = mlp->ptr<torch::nn::LinearImpl>(0);
    const auto activation = mlp->ptr<torch::nn::SiLUImpl>(1);
    const auto linear2 = mlp->ptr<torch::nn::LinearImpl>(2);
    TORCH_CHECK(linear1 && activation && linear2, "Invalid context MLP structure");
    auto output = at::linear(input, linear1->weight, linear1->bias);
    output = activation->forward(output);
    return at::linear(output, linear2->weight, linear2->bias);
}

torch::Tensor RunTransformerMlp(
    const torch::nn::Sequential& mlp,
    const torch::Tensor& input)
{
    const auto linear1 = mlp->ptr<torch::nn::LinearImpl>(0);
    const auto activation = mlp->ptr<torch::nn::GELUImpl>(1);
    const auto dropout1 = mlp->ptr<torch::nn::DropoutImpl>(2);
    const auto linear2 = mlp->ptr<torch::nn::LinearImpl>(3);
    const auto dropout2 = mlp->ptr<torch::nn::DropoutImpl>(4);
    TORCH_CHECK(
        linear1 && activation && dropout1 && linear2 && dropout2,
        "Invalid transformer MLP structure");
    auto output = at::linear(input, linear1->weight, linear1->bias);
    output = activation->forward(output);
    output = dropout1->forward(output);
    output = at::linear(output, linear2->weight, linear2->bias);
    return dropout2->forward(output);
}

torch::Tensor ModulateTime(
    const torch::Tensor& input,
    const torch::Tensor& scale,
    const torch::Tensor& shift)
{
    return input * (1.0 + scale.unsqueeze(1)) + shift.unsqueeze(1);
}

torch::Tensor ModulateFilm(
    const torch::Tensor& input,
    const torch::Tensor& scale,
    const torch::Tensor& shift)
{
    return input * (1.0 + scale) + shift;
}

void RequireShape(
    const torch::Tensor& tensor,
    const std::vector<int64_t>& expected,
    const char* label)
{
    TORCH_CHECK(
        tensor.sizes().vec() == expected,
        label,
        " shape mismatch: expected ",
        expected,
        ", got ",
        tensor.sizes());
}

std::vector<torch::Tensor> Chunk(const torch::Tensor& input, const int64_t chunks)
{
    auto values = input.chunk(chunks, -1);
    TORCH_CHECK(
        static_cast<int64_t>(values.size()) == chunks,
        "Tensor did not split into the requested chunk count");
    return values;
}

} // namespace

WaveformRotaryEmbedding BuildWaveformRotaryEmbedding1d(
    const torch::Tensor& positions,
    const int64_t dim,
    const double maxPeriod)
{
    TORCH_CHECK(dim > 0 && dim % 2 == 0, "Rotary dim must be a positive even integer");
    TORCH_CHECK(positions.dim() == 1, "Rotary positions must be one-dimensional");

    const auto options = torch::TensorOptions()
                             .device(positions.device())
                             .dtype(torch::kFloat32);
    auto exponent = torch::arange(0, dim, 2, options) / static_cast<double>(dim);
    const auto frequencies = torch::exp(-std::log(maxPeriod) * exponent);
    const auto angles = positions.to(torch::kFloat32).unsqueeze(1) * frequencies.unsqueeze(0);
    WaveformRotaryEmbedding embedding{
        .cosine = torch::cos(angles).unsqueeze(0).unsqueeze(0),
        .sine = torch::sin(angles).unsqueeze(0).unsqueeze(0),
    };
    TORCH_CHECK(
        embedding.cosine.size(-1) == dim / 2,
        "Unexpected rotary embedding width");
    return embedding;
}

torch::Tensor ApplyWaveformRotaryEmbedding(
    const torch::Tensor& input,
    const WaveformRotaryEmbedding& rotaryEmbedding)
{
    if (!rotaryEmbedding.Defined())
    {
        return input;
    }
    TORCH_CHECK(
        input.size(-1) > 0 && input.size(-1) % 2 == 0,
        "Rotary embedding requires an even attention head dimension");
    TORCH_CHECK(
        rotaryEmbedding.cosine.size(-2) == input.size(-2) &&
            rotaryEmbedding.sine.size(-2) == input.size(-2),
        "Rotary token length mismatch");
    TORCH_CHECK(
        rotaryEmbedding.cosine.size(-1) == input.size(-1) / 2 &&
            rotaryEmbedding.sine.size(-1) == input.size(-1) / 2,
        "Rotary head width mismatch");

    const auto inputFloat = input.to(torch::kFloat32);
    const auto even = inputFloat.slice(-1, 0, input.size(-1), 2);
    const auto odd = inputFloat.slice(-1, 1, input.size(-1), 2);
    const auto cosine = rotaryEmbedding.cosine.to(input.device());
    const auto sine = rotaryEmbedding.sine.to(input.device());
    const auto outputEven = even * cosine - odd * sine;
    const auto outputOdd = even * sine + odd * cosine;
    return torch::stack({outputEven, outputOdd}, -1)
        .flatten(-2, -1)
        .to(input.scalar_type());
}

WaveformRotaryAttentionImpl::WaveformRotaryAttentionImpl(
    const int64_t hiddenDim,
    const int64_t numHeads,
    const double dropout)
    : hiddenDim_(hiddenDim),
      numHeads_(numHeads),
      dropout_(dropout)
{
    TORCH_CHECK(hiddenDim_ > 0, "hiddenDim must be > 0");
    TORCH_CHECK(numHeads_ > 0, "numHeads must be > 0");
    TORCH_CHECK(hiddenDim_ % numHeads_ == 0, "hiddenDim must be divisible by numHeads");
    headDim_ = hiddenDim_ / numHeads_;

    qProj = register_module("q_proj", torch::nn::Linear(hiddenDim_, hiddenDim_));
    kProj = register_module("k_proj", torch::nn::Linear(hiddenDim_, hiddenDim_));
    vProj = register_module("v_proj", torch::nn::Linear(hiddenDim_, hiddenDim_));
    outProj = register_module("out_proj", torch::nn::Linear(hiddenDim_, hiddenDim_));
    qNorm = register_module("q_norm", RMSNorm(headDim_));
    kNorm = register_module("k_norm", RMSNorm(headDim_));
}

torch::Tensor WaveformRotaryAttentionImpl::SplitHeads(const torch::Tensor& input) const
{
    TORCH_CHECK(input.dim() == 3, "Attention input must be [B,N,H]");
    const auto batchSize = input.size(0);
    const auto numTokens = input.size(1);
    TORCH_CHECK(input.size(2) == hiddenDim_, "Attention hidden width mismatch");
    return input.reshape({batchSize, numTokens, numHeads_, headDim_})
        .transpose(1, 2)
        .contiguous();
}

torch::Tensor WaveformRotaryAttentionImpl::MergeHeads(const torch::Tensor& input) const
{
    TORCH_CHECK(input.dim() == 4, "Attention heads must be [B,H,N,D]");
    return input.transpose(1, 2)
        .reshape({input.size(0), input.size(2), hiddenDim_})
        .contiguous();
}

std::tuple<torch::Tensor, torch::Tensor> WaveformRotaryAttentionImpl::ProjectKeyValue(
    const torch::Tensor& key,
    const torch::Tensor& value,
    const WaveformRotaryEmbedding& keyRotaryEmbedding)
{
    auto projectedKey = kNorm->forward(SplitHeads(ApplyLinear(key, kProj)));
    auto projectedValue = SplitHeads(ApplyLinear(value, vProj));
    projectedKey = ApplyWaveformRotaryEmbedding(projectedKey, keyRotaryEmbedding);
    return {projectedKey.contiguous(), projectedValue.contiguous()};
}

torch::Tensor WaveformRotaryAttentionImpl::forward(
    const torch::Tensor& query,
    const torch::Tensor& key,
    const torch::Tensor& value,
    const torch::Tensor& keyPaddingMask,
    const WaveformRotaryEmbedding& queryRotaryEmbedding,
    const WaveformRotaryEmbedding& keyRotaryEmbedding)
{
    auto q = qNorm->forward(SplitHeads(ApplyLinear(query, qProj)));
    q = ApplyWaveformRotaryEmbedding(q, queryRotaryEmbedding);
    auto [k, v] = ProjectKeyValue(key, value, keyRotaryEmbedding);

    torch::Tensor attentionMask;
    if (keyPaddingMask.defined())
    {
        RequireShape(
            keyPaddingMask,
            {query.size(0), key.size(1)},
            "key_padding_mask");
        attentionMask = torch::logical_not(keyPaddingMask.to(torch::kBool))
                            .unsqueeze(1)
                            .unsqueeze(1);
    }

    const auto output = at::scaled_dot_product_attention(
        q.contiguous(),
        k.contiguous(),
        v.contiguous(),
        attentionMask,
        is_training() ? dropout_ : 0.0,
        false);
    return ApplyLinear(MergeHeads(output), outProj);
}

WaveformDiTTransformerBlockImpl::WaveformDiTTransformerBlockImpl(
    const int64_t hiddenDim,
    const int64_t numHeads,
    const double mlpRatio,
    const double dropout)
{
    const int64_t mlpHidden = static_cast<int64_t>(hiddenDim * mlpRatio);

    norm1 = register_module("norm1", RMSNorm(hiddenDim));
    selfAttn = register_module(
        "self_attn",
        WaveformRotaryAttention(hiddenDim, numHeads, dropout));
    dropout1 = register_module(
        "dropout1",
        torch::nn::Dropout(torch::nn::DropoutOptions(dropout)));

    norm2 = register_module("norm2", RMSNorm(hiddenDim));
    crossAttn = register_module(
        "cross_attn",
        WaveformRotaryAttention(hiddenDim, numHeads, dropout));
    dropout2 = register_module(
        "dropout2",
        torch::nn::Dropout(torch::nn::DropoutOptions(dropout)));

    norm3 = register_module("norm3", RMSNorm(hiddenDim));
    mlp = register_module(
        "mlp",
        torch::nn::Sequential(
            torch::nn::Linear(hiddenDim, mlpHidden),
            torch::nn::GELU(),
            torch::nn::Dropout(torch::nn::DropoutOptions(dropout)),
            torch::nn::Linear(mlpHidden, hiddenDim),
            torch::nn::Dropout(torch::nn::DropoutOptions(dropout))));

    timeMod = register_module("time_mod", torch::nn::Linear(hiddenDim, hiddenDim * 6));
    condMod = register_module("cond_mod", torch::nn::Linear(hiddenDim, hiddenDim * 6));
    condKvNorm = register_module("cond_kv_norm", RMSNorm(hiddenDim));
}

torch::Tensor WaveformDiTTransformerBlockImpl::forward(
    const torch::Tensor& xTokens,
    const torch::Tensor& condTokens,
    const torch::Tensor& timeContext,
    const torch::Tensor& padMaskX,
    const torch::Tensor& padMaskCond,
    const torch::Tensor& keepMaskX,
    const WaveformRotaryEmbedding& ropeX,
    const WaveformRotaryEmbedding& ropeCond)
{
    auto x = xTokens;
    const auto timeChunks = Chunk(ApplyLinear(timeContext, timeMod), 6);

    auto condModulated = ApplyLinear(condTokens, condMod);
    const int64_t memoryLength = std::max<int64_t>(0, xTokens.size(1) - condTokens.size(1));
    if (memoryLength > 0)
    {
        condModulated = at::constant_pad_nd(condModulated, {0, 0, memoryLength, 0}, 0.0);
    }
    const auto condChunks = Chunk(condModulated, 6);

    auto h = norm1->forward(x);
    h = ModulateTime(h, timeChunks[0], timeChunks[1]);
    h = ModulateFilm(h, condChunks[0], condChunks[1]);
    h = selfAttn->forward(
        h,
        h,
        h,
        padMaskX.defined() ? padMaskX.clone() : torch::Tensor(),
        ropeX,
        ropeX);
    x = x + dropout1->forward(h);

    auto q = norm2->forward(x);
    q = ModulateTime(q, timeChunks[2], timeChunks[3]);
    q = ModulateFilm(q, condChunks[2], condChunks[3]);
    const auto kv = condKvNorm->forward(condTokens);
    h = crossAttn->forward(
        q,
        kv,
        kv,
        padMaskCond.defined() ? padMaskCond.clone() : torch::Tensor(),
        ropeX,
        ropeCond);
    x = x + dropout2->forward(h);

    h = norm3->forward(x);
    h = ModulateTime(h, timeChunks[4], timeChunks[5]);
    h = ModulateFilm(h, condChunks[4], condChunks[5]);
    x = x + RunTransformerMlp(mlp, h);

    if (keepMaskX.defined())
    {
        x = x * keepMaskX.to(x.scalar_type()).unsqueeze(-1);
    }
    return x;
}

WaveformDiTRefinementBlockImpl::WaveformDiTRefinementBlockImpl(
    const int64_t semanticDim,
    const int64_t waveformHiddenDim,
    const int64_t numMicroTokens,
    const int64_t numHeads,
    const double mlpRatio,
    const double dropout)
    : semanticDim_(semanticDim),
      waveformHiddenDim_(waveformHiddenDim),
      numMicroTokens_(numMicroTokens)
{
    TORCH_CHECK(numMicroTokens_ > 0, "numMicroTokens must be > 0");
    const int64_t mlpHidden = std::max<int64_t>(
        1,
        static_cast<int64_t>(waveformHiddenDim_ * mlpRatio));

    semanticMod = register_module(
        "semantic_mod",
        torch::nn::Linear(
            semanticDim_,
            numMicroTokens_ * waveformHiddenDim_ * 6));
    torch::nn::init::zeros_(semanticMod->weight);
    torch::nn::init::zeros_(semanticMod->bias);
    condMod = register_module(
        "cond_mod",
        torch::nn::Linear(waveformHiddenDim_, waveformHiddenDim_ * 4));
    torch::nn::init::zeros_(condMod->weight);
    torch::nn::init::zeros_(condMod->bias);

    semanticNorm = register_module("semantic_norm", RMSNorm(semanticDim_));
    normAttn = register_module("norm_attn", RMSNorm(waveformHiddenDim_));
    condNormAttn = register_module("cond_norm_attn", RMSNorm(waveformHiddenDim_));
    condNormMod = register_module("cond_norm_mod", RMSNorm(waveformHiddenDim_));
    compact = register_module(
        "compact",
        torch::nn::Linear(numMicroTokens_ * waveformHiddenDim_, semanticDim_));
    condCompact = register_module(
        "cond_compact",
        torch::nn::Linear(numMicroTokens_ * waveformHiddenDim_, semanticDim_));
    compactNorm = register_module("compact_norm", RMSNorm(semanticDim_));
    crossQNorm = register_module("cross_q_norm", RMSNorm(semanticDim_));
    condKvNorm = register_module("cond_kv_norm", RMSNorm(semanticDim_));
    selfAttn = register_module(
        "self_attn",
        WaveformRotaryAttention(semanticDim_, numHeads, dropout));
    dropoutAttn = register_module(
        "dropout_attn",
        torch::nn::Dropout(torch::nn::DropoutOptions(dropout)));
    crossAttn = register_module(
        "cross_attn",
        WaveformRotaryAttention(semanticDim_, numHeads, dropout));
    dropoutCross = register_module(
        "dropout_cross",
        torch::nn::Dropout(torch::nn::DropoutOptions(dropout)));
    expand = register_module(
        "expand",
        torch::nn::Linear(semanticDim_, numMicroTokens_ * waveformHiddenDim_));
    normMlp = register_module("norm_mlp", RMSNorm(waveformHiddenDim_));
    mlp = register_module(
        "mlp",
        torch::nn::Sequential(
            torch::nn::Linear(waveformHiddenDim_, mlpHidden),
            torch::nn::GELU(),
            torch::nn::Dropout(torch::nn::DropoutOptions(dropout)),
            torch::nn::Linear(mlpHidden, waveformHiddenDim_),
            torch::nn::Dropout(torch::nn::DropoutOptions(dropout))));
}

torch::Tensor WaveformDiTRefinementBlockImpl::forward(
    const torch::Tensor& waveformTokensInput,
    const torch::Tensor& semanticTokens,
    const torch::Tensor& condWaveformTokens,
    const torch::Tensor& memoryTokens,
    const torch::Tensor& positionalEmbedding,
    const torch::Tensor& padMask,
    const torch::Tensor& keepMask,
    const WaveformRotaryEmbedding& ropeSelf,
    const WaveformRotaryEmbedding& ropeFrames)
{
    TORCH_CHECK(waveformTokensInput.dim() == 4, "waveformTokens must be [B,T,K,D]");
    const int64_t batchSize = waveformTokensInput.size(0);
    const int64_t numFrames = waveformTokensInput.size(1);
    const int64_t numMicro = waveformTokensInput.size(2);
    const int64_t width = waveformTokensInput.size(3);
    TORCH_CHECK(
        numMicro == numMicroTokens_ && width == waveformHiddenDim_,
        "Waveform token shape mismatch");
    if (condWaveformTokens.defined())
    {
        TORCH_CHECK(
            condWaveformTokens.sizes() == waveformTokensInput.sizes(),
            "Conditioning waveform tokens must match waveform tokens");
    }
    RequireShape(
        semanticTokens,
        {batchSize, numFrames, semanticDim_},
        "semantic_tokens");
    if (memoryTokens.defined())
    {
        TORCH_CHECK(
            memoryTokens.dim() == 3 &&
                memoryTokens.size(0) == batchSize &&
                memoryTokens.size(2) == semanticDim_,
            "Memory tokens must be [B,M,H]");
    }

    auto semanticModulation = ApplyLinear(semanticNorm->forward(semanticTokens), semanticMod)
                                  .reshape(
                                      {batchSize,
                                       numFrames,
                                       numMicroTokens_,
                                       6,
                                       waveformHiddenDim_});
    const auto semanticChunks = semanticModulation.unbind(3);
    TORCH_CHECK(semanticChunks.size() == 6, "Invalid semantic modulation shape");
    const auto& shiftAttn = semanticChunks[0];
    const auto& scaleAttn = semanticChunks[1];
    const auto& gateAttn = semanticChunks[2];
    const auto& shiftMlp = semanticChunks[3];
    const auto& scaleMlp = semanticChunks[4];
    const auto& gateMlp = semanticChunks[5];

    torch::Tensor condShiftAttn;
    torch::Tensor condScaleAttn;
    torch::Tensor condShiftMlp;
    torch::Tensor condScaleMlp;
    if (condWaveformTokens.defined())
    {
        const auto condChunks = Chunk(
            ApplyLinear(condNormMod->forward(condWaveformTokens), condMod),
            4);
        condShiftAttn = condChunks[0];
        condScaleAttn = condChunks[1];
        condShiftMlp = condChunks[2];
        condScaleMlp = condChunks[3];
    }

    auto waveformTokens = waveformTokensInput;
    auto h = normAttn->forward(waveformTokens);
    h = h * (1.0 + scaleAttn) + shiftAttn;
    if (condShiftAttn.defined())
    {
        h = h * (1.0 + condScaleAttn) + condShiftAttn;
    }
    auto compactTokens = ApplyLinear(
        h.reshape({batchSize, numFrames, numMicro * width}),
        compact);
    compactTokens = compactNorm->forward(compactTokens);

    torch::Tensor condCompactTokens;
    if (condWaveformTokens.defined())
    {
        const auto condH = condNormAttn->forward(condWaveformTokens);
        condCompactTokens = ApplyLinear(
            condH.reshape({batchSize, numFrames, numMicro * width}),
            condCompact);
    }
    if (positionalEmbedding.defined())
    {
        RequireShape(
            positionalEmbedding,
            {numFrames, semanticDim_},
            "positional_embedding");
        compactTokens = compactTokens + positionalEmbedding
                                            .to(compactTokens.device(), compactTokens.scalar_type())
                                            .unsqueeze(0);
        if (condCompactTokens.defined())
        {
            condCompactTokens = condCompactTokens + positionalEmbedding
                                                        .to(
                                                            condCompactTokens.device(),
                                                            condCompactTokens.scalar_type())
                                                        .unsqueeze(0);
        }
    }

    auto attentionPadMask = padMask.defined() ? padMask.clone() : torch::Tensor();
    auto compactForAttention = compactTokens;
    int64_t memoryLength = 0;
    if (memoryTokens.defined() && memoryTokens.size(1) > 0)
    {
        memoryLength = memoryTokens.size(1);
        compactForAttention = torch::cat(
            {memoryTokens.to(compactTokens.scalar_type()), compactTokens},
            1);
        if (attentionPadMask.defined())
        {
            const auto memoryPad = torch::zeros(
                {batchSize, memoryLength},
                torch::TensorOptions()
                    .device(attentionPadMask.device())
                    .dtype(torch::kBool));
            attentionPadMask = torch::cat({memoryPad, attentionPadMask}, 1);
        }
    }

    const auto selfAttended = selfAttn->forward(
        compactForAttention,
        compactForAttention,
        compactForAttention,
        attentionPadMask,
        ropeSelf,
        ropeSelf);
    auto attended = compactForAttention + dropoutAttn->forward(selfAttended);
    if (memoryLength > 0)
    {
        attended = attended.slice(1, memoryLength);
    }

    if (condCompactTokens.defined())
    {
        torch::Tensor condAttentionPadMask;
        if (attentionPadMask.defined())
        {
            condAttentionPadMask = memoryLength > 0
                                       ? attentionPadMask.slice(1, memoryLength)
                                       : attentionPadMask;
        }
        const auto q = crossQNorm->forward(attended);
        const auto kv = condKvNorm->forward(condCompactTokens);
        const auto cross = crossAttn->forward(
            q,
            kv,
            kv,
            condAttentionPadMask,
            ropeFrames,
            ropeFrames);
        attended = attended + dropoutCross->forward(cross);
    }

    const auto expanded = ApplyLinear(attended, expand)
                              .reshape(
                                  {batchSize,
                                   numFrames,
                                   numMicro,
                                   width});
    waveformTokens = waveformTokens + gateAttn * expanded;

    h = normMlp->forward(waveformTokens);
    h = h * (1.0 + scaleMlp) + shiftMlp;
    if (condShiftMlp.defined())
    {
        h = h * (1.0 + condScaleMlp) + condShiftMlp;
    }
    waveformTokens = waveformTokens + gateMlp * RunTransformerMlp(mlp, h);

    if (keepMask.defined())
    {
        waveformTokens = waveformTokens * keepMask
                                              .to(waveformTokens.scalar_type())
                                              .unsqueeze(-1)
                                              .unsqueeze(-1);
    }
    return waveformTokens;
}

WaveformFinalOutputBlockImpl::WaveformFinalOutputBlockImpl(
    const int64_t hiddenDim,
    const int64_t outputDim,
    const int64_t kernelSize,
    const bool zeroInitialize)
    : hiddenDim_(hiddenDim),
      outputDim_(outputDim),
      kernelSize_(kernelSize)
{
    TORCH_CHECK(hiddenDim_ > 0, "hiddenDim must be > 0");
    TORCH_CHECK(outputDim_ > 0, "outputDim must be > 0");
    TORCH_CHECK(
        kernelSize_ > 0 && kernelSize_ % 2 == 1,
        "kernelSize must be a positive odd integer");

    contextNorm = register_module("context_norm", RMSNorm(hiddenDim_));
    adaLnModulation = register_module(
        "adaLN_modulation",
        torch::nn::Sequential(
            torch::nn::SiLU(),
            torch::nn::Linear(hiddenDim_, hiddenDim_ * 2)));
    norm = register_module("norm", RMSNorm(hiddenDim_));
    conv = register_module(
        "conv",
        torch::nn::Conv1d(
            torch::nn::Conv1dOptions(hiddenDim_, outputDim_, kernelSize_)
                .padding(kernelSize_ / 2)));

    if (zeroInitialize)
    {
        const auto modulation = adaLnModulation->ptr<torch::nn::LinearImpl>(1);
        TORCH_CHECK(modulation, "Invalid final AdaLN structure");
        torch::nn::init::zeros_(modulation->weight);
        torch::nn::init::zeros_(modulation->bias);
        torch::nn::init::zeros_(conv->weight);
        torch::nn::init::zeros_(conv->bias);
    }
}

torch::Tensor WaveformFinalOutputBlockImpl::forward(
    const torch::Tensor& tokens,
    const torch::Tensor& conditioningInput)
{
    TORCH_CHECK(tokens.dim() == 3, "Final output tokens must be [B,T,H]");
    const int64_t batchSize = tokens.size(0);
    const int64_t numFrames = tokens.size(1);
    TORCH_CHECK(tokens.size(2) == hiddenDim_, "Final output hidden width mismatch");

    auto conditioning = conditioningInput;
    if (conditioning.dim() == 2)
    {
        conditioning = conditioning.unsqueeze(1).expand({batchSize, numFrames, -1});
    }
    RequireShape(
        conditioning,
        {batchSize, numFrames, hiddenDim_},
        "final conditioning");

    const auto normalizedConditioning = contextNorm->forward(conditioning);
    const auto activation = adaLnModulation->ptr<torch::nn::SiLUImpl>(0);
    const auto projection = adaLnModulation->ptr<torch::nn::LinearImpl>(1);
    TORCH_CHECK(activation && projection, "Invalid final AdaLN structure");
    auto modulation = activation->forward(normalizedConditioning);
    modulation = at::linear(modulation, projection->weight, projection->bias);
    const auto modulationChunks = Chunk(modulation, 2);
    const auto& shift = modulationChunks[0];
    const auto& scale = modulationChunks[1];

    auto hidden = norm->forward(tokens);
    hidden = hidden * (1.0 + scale) + shift;
    return conv->forward(hidden.transpose(1, 2)).transpose(1, 2);
}

WaveformSpatialDiTImpl::WaveformSpatialDiTImpl(const SpatialDiTConfig& config)
    : config_(config)
{
    TORCH_CHECK(
        config_.architecture == SpatialModelArchitecture::Waveform,
        "WaveformSpatialDiT requires waveform architecture config");
    TORCH_CHECK(config_.targetChannels > 0, "targetChannels must be > 0");
    TORCH_CHECK(config_.condChannels > 0, "condChannels must be > 0");
    TORCH_CHECK(config_.patchSize > 0, "patchSize must be > 0");
    TORCH_CHECK(config_.hiddenDim > 0, "hiddenDim must be > 0");
    TORCH_CHECK(config_.numLayers >= 0, "numLayers must be >= 0");
    TORCH_CHECK(config_.numHeads > 0, "numHeads must be > 0");
    TORCH_CHECK(
        config_.hiddenDim % config_.numHeads == 0,
        "hiddenDim must be divisible by numHeads");
    TORCH_CHECK(config_.waveformLevelDepth >= 0, "waveformLevelDepth must be >= 0");
    TORCH_CHECK(
        config_.finalOutputKernelSize > 0 && config_.finalOutputKernelSize % 2 == 1,
        "finalOutputKernelSize must be a positive odd integer");
    TORCH_CHECK(config_.ropeTheta > 1.0, "ropeTheta must be > 1");
    if (config_.ropeEnabled)
    {
        TORCH_CHECK(
            (config_.hiddenDim / config_.numHeads) % 2 == 0,
            "RoPE requires an even main attention head dimension");
    }
    if (config_.waveformLevelDepth > 0)
    {
        TORCH_CHECK(
            config_.waveformMicroPatchSize > 0,
            "waveformMicroPatchSize must be > 0");
        TORCH_CHECK(
            config_.patchSize % config_.waveformMicroPatchSize == 0,
            "patchSize must be divisible by waveformMicroPatchSize");
        TORCH_CHECK(config_.waveformHiddenDim > 0, "waveformHiddenDim must be > 0");
        TORCH_CHECK(config_.waveformNumHeads > 0, "waveformNumHeads must be > 0");
        TORCH_CHECK(
            config_.hiddenDim % config_.waveformNumHeads == 0,
            "hiddenDim must be divisible by waveformNumHeads");
        if (config_.ropeEnabled)
        {
            TORCH_CHECK(
                (config_.hiddenDim / config_.waveformNumHeads) % 2 == 0,
                "RoPE requires an even waveform attention head dimension");
        }
        TORCH_CHECK(config_.waveformMlpRatio > 0.0, "waveformMlpRatio must be > 0");
    }

    const double dropout = config_.dropout;
    const int64_t targetTokenDim =
        static_cast<int64_t>(config_.targetChannels) * config_.patchSize;
    const int64_t condTokenDim =
        static_cast<int64_t>(config_.condChannels) * config_.patchSize;

    targetIn = register_module(
        "target_in",
        torch::nn::Linear(targetTokenDim, config_.hiddenDim));
    condIn = register_module(
        "cond_in",
        torch::nn::Linear(condTokenDim, config_.hiddenDim));
    timeMlp = register_module(
        "time_mlp",
        torch::nn::Sequential(
            torch::nn::Linear(config_.timestepEmbedDim, config_.hiddenDim * 4),
            torch::nn::SiLU(),
            torch::nn::Linear(config_.hiddenDim * 4, config_.hiddenDim)));

    if (config_.mixStyleDim > 0)
    {
        mixStyleMlp = register_module(
            "mix_style_mlp",
            torch::nn::Sequential(
                torch::nn::Linear(config_.mixStyleDim, config_.hiddenDim * 4),
                torch::nn::SiLU(),
                torch::nn::Linear(config_.hiddenDim * 4, config_.hiddenDim)));
        const auto finalLinear = mixStyleMlp->ptr<torch::nn::LinearImpl>(2);
        torch::nn::init::zeros_(finalLinear->weight);
        torch::nn::init::zeros_(finalLinear->bias);
    }
    if (config_.amplitudeGainConditioning)
    {
        amplitudeGainMlp = register_module(
            "amplitude_gain_mlp",
            torch::nn::Sequential(
                torch::nn::Linear(1, config_.hiddenDim * 4),
                torch::nn::SiLU(),
                torch::nn::Linear(config_.hiddenDim * 4, config_.hiddenDim)));
        const auto finalLinear = amplitudeGainMlp->ptr<torch::nn::LinearImpl>(2);
        torch::nn::init::zeros_(finalLinear->weight);
        torch::nn::init::zeros_(finalLinear->bias);
    }

    register_module("blocks", blocks);
    for (int layerIndex = 0; layerIndex < config_.numLayers; ++layerIndex)
    {
        blocks->push_back(WaveformDiTTransformerBlock(
            config_.hiddenDim,
            config_.numHeads,
            config_.mlpRatio,
            dropout));
    }

    finalOutput = register_module(
        "final_output",
        WaveformFinalOutputBlock(
            config_.hiddenDim,
            targetTokenDim,
            config_.finalOutputKernelSize,
            config_.finalOutputZeroInit));

    register_module("waveform_blocks", waveformBlocks);
    if (config_.waveformLevelDepth > 0)
    {
        const int64_t numMicroTokens =
            config_.patchSize / config_.waveformMicroPatchSize;
        const int64_t waveformMicroDim =
            static_cast<int64_t>(config_.targetChannels) *
            config_.waveformMicroPatchSize;
        const int64_t waveformCondMicroDim =
            static_cast<int64_t>(config_.condChannels) *
            config_.waveformMicroPatchSize;
        waveformIn = register_module(
            "waveform_in",
            torch::nn::Linear(waveformMicroDim, config_.waveformHiddenDim));
        waveformCondIn = register_module(
            "waveform_cond_in",
            torch::nn::Linear(waveformCondMicroDim, config_.waveformHiddenDim));
        for (int layerIndex = 0; layerIndex < config_.waveformLevelDepth; ++layerIndex)
        {
            waveformBlocks->push_back(WaveformDiTRefinementBlock(
                config_.hiddenDim,
                config_.waveformHiddenDim,
                numMicroTokens,
                config_.waveformNumHeads,
                config_.waveformMlpRatio,
                dropout));
        }
        waveformNorm = register_module(
            "waveform_norm",
            RMSNorm(config_.waveformHiddenDim));
        waveformOut = register_module(
            "waveform_out",
            torch::nn::Linear(config_.waveformHiddenDim, waveformMicroDim));
        torch::nn::init::normal_(waveformOut->weight, 0.0, 1.0e-3);
        torch::nn::init::zeros_(waveformOut->bias);
    }

    if (config_.numMemoryTokens > 0)
    {
        memInit = register_parameter(
            "mem_init",
            torch::randn({config_.numMemoryTokens, config_.hiddenDim}) * 0.02);
    }
}

torch::Tensor WaveformSpatialDiTImpl::InitMemory(
    const int64_t batchSize,
    const torch::Device& device,
    const torch::Dtype dtype) const
{
    if (!memInit.defined())
    {
        return {};
    }
    return memInit.unsqueeze(0)
        .expand({batchSize, -1, -1})
        .to(torch::TensorOptions().device(device).dtype(dtype))
        .contiguous();
}

torch::Tensor WaveformSpatialDiTImpl::AsBatchTimesteps(
    const torch::Tensor& input,
    const int64_t batchSize) const
{
    auto timestep = input;
    if (timestep.dim() == 0)
    {
        return timestep.view({1}).repeat({batchSize});
    }
    TORCH_CHECK(timestep.size(0) == batchSize, "Timestep batch mismatch");
    if (timestep.dim() == 1)
    {
        return timestep;
    }
    return timestep.reshape({batchSize, -1}).select(1, 0);
}

std::tuple<WaveformRotaryEmbedding, WaveformRotaryEmbedding>
WaveformSpatialDiTImpl::RotaryEmbeddings(
    const int64_t numFrames,
    const int64_t memoryTokens,
    const int64_t headDim,
    const torch::Device& device) const
{
    if (!config_.ropeEnabled)
    {
        return {};
    }
    const auto options = torch::TensorOptions().device(device).dtype(torch::kFloat32);
    const auto framePositions = torch::arange(numFrames, options);
    const auto frameRope = BuildWaveformRotaryEmbedding1d(
        framePositions,
        headDim,
        config_.ropeTheta);
    if (memoryTokens <= 0)
    {
        return {frameRope, frameRope};
    }
    const auto memoryPositions = torch::zeros({memoryTokens}, options);
    const auto xPositions = torch::cat({memoryPositions, framePositions}, 0);
    return {
        BuildWaveformRotaryEmbedding1d(xPositions, headDim, config_.ropeTheta),
        frameRope,
    };
}

torch::Tensor WaveformSpatialDiTImpl::RefineWaveform(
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
    const WaveformRotaryEmbedding& ropeFrames)
{
    if (config_.waveformLevelDepth <= 0 || !waveformIn || !waveformCondIn ||
        !waveformNorm || !waveformOut)
    {
        return coarseTokens;
    }

    auto waveformRopeSelf = ropeSelf;
    auto waveformRopeFrames = ropeFrames;
    const int64_t waveformHeadDim = config_.hiddenDim / config_.waveformNumHeads;
    if (config_.ropeEnabled && waveformHeadDim != config_.hiddenDim / config_.numHeads)
    {
        std::tie(waveformRopeSelf, waveformRopeFrames) = RotaryEmbeddings(
            coarseTokens.size(1),
            memoryTokens.defined() ? memoryTokens.size(1) : 0,
            waveformHeadDim,
            coarseTokens.device());
    }

    const int64_t batchSize = zt.size(0);
    const int64_t patchSize = zt.size(2);
    const int64_t numFrames = zt.size(3);
    TORCH_CHECK(
        zCond.size(0) == batchSize &&
            zCond.size(2) == patchSize &&
            zCond.size(3) == numFrames,
        "Conditioning patches must align with target patches");
    const int64_t microSize = config_.waveformMicroPatchSize;
    const int64_t numMicro = patchSize / microSize;

    const auto micro = coarseTokens
                           .reshape(
                               {batchSize,
                                numFrames,
                                config_.targetChannels,
                                patchSize})
                           .permute({0, 1, 3, 2})
                           .reshape(
                               {batchSize,
                                numFrames,
                                numMicro,
                                microSize * config_.targetChannels})
                           .contiguous();
    auto waveformTokens = ApplyLinear(micro, waveformIn);
    const auto condMicro = zCond.permute({0, 3, 2, 1})
                               .reshape(
                                   {batchSize,
                                    numFrames,
                                    numMicro,
                                    microSize * config_.condChannels})
                               .contiguous();
    const auto condWaveformTokens = ApplyLinear(condMicro, waveformCondIn);
    const auto waveformSemantic = semanticTokens + timeContext.unsqueeze(1);

    for (const auto& blockBase : *waveformBlocks)
    {
        const auto block =
            std::dynamic_pointer_cast<WaveformDiTRefinementBlockImpl>(blockBase);
        TORCH_CHECK(block, "waveform_blocks contains an unexpected module type");
        waveformTokens = block->forward(
            waveformTokens,
            waveformSemantic,
            condWaveformTokens,
            memoryTokens,
            positionalEmbedding,
            framePadMask,
            frameKeepMask,
            waveformRopeSelf,
            waveformRopeFrames);
    }

    const auto residualMicro = ApplyLinear(
        waveformNorm->forward(waveformTokens),
        waveformOut);
    const auto residualTokens = residualMicro
                                    .reshape(
                                        {batchSize,
                                         numFrames,
                                         patchSize,
                                         config_.targetChannels})
                                    .permute({0, 1, 3, 2})
                                    .reshape(
                                        {batchSize,
                                         numFrames,
                                         config_.targetChannels * patchSize})
                                    .contiguous();
    return coarseTokens + residualTokens;
}

torch::Tensor WaveformSpatialDiTImpl::forward(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mixStyle,
    const torch::Tensor& mixStyleMask,
    const torch::Tensor& amplitudeGain,
    const torch::Tensor& mem)
{
    return std::get<0>(ForwardImpl(
        zt,
        t,
        zCond,
        validMask,
        mixStyle,
        mixStyleMask,
        amplitudeGain,
        mem));
}

std::tuple<torch::Tensor, torch::Tensor> WaveformSpatialDiTImpl::ForwardWithMemory(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mixStyle,
    const torch::Tensor& mixStyleMask,
    const torch::Tensor& amplitudeGain,
    const torch::Tensor& mem)
{
    return ForwardImpl(
        zt,
        t,
        zCond,
        validMask,
        mixStyle,
        mixStyleMask,
        amplitudeGain,
        mem);
}

std::tuple<torch::Tensor, torch::Tensor> WaveformSpatialDiTImpl::ForwardImpl(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mixStyle,
    const torch::Tensor& mixStyleMask,
    const torch::Tensor& amplitudeGain,
    const torch::Tensor& memInput)
{
    TORCH_CHECK(zt.dim() == 4, "zt must be [B,C,P,T]");
    TORCH_CHECK(zCond.dim() == 4, "zCond must be [B,C,P,T]");
    const int64_t batchSize = zt.size(0);
    const int64_t numFrames = zt.size(3);
    TORCH_CHECK(zt.size(1) == config_.targetChannels, "Unexpected target channel count");
    TORCH_CHECK(zt.size(2) == config_.patchSize, "Unexpected target patch size");
    RequireShape(
        zCond,
        {batchSize, config_.condChannels, config_.patchSize, numFrames},
        "z_cond");

    torch::Tensor frameKeepMask;
    torch::Tensor framePadMask;
    if (validMask.defined())
    {
        RequireShape(validMask, {batchSize, numFrames}, "valid_mask");
        frameKeepMask = validMask.to(torch::kBool).clone();
        framePadMask = torch::logical_not(frameKeepMask);
    }

    auto xTokens = zt.permute({0, 3, 1, 2}).reshape({batchSize, numFrames, -1});
    auto condTokens =
        zCond.permute({0, 3, 1, 2}).reshape({batchSize, numFrames, -1});
    xTokens = ApplyLinear(xTokens, targetIn);
    condTokens = ApplyLinear(condTokens, condIn);

    const auto positionalEmbedding = PositionalEmbedding1d(
                                         numFrames,
                                         config_.hiddenDim,
                                         zt.device(),
                                         config_.maxPeriod)
                                         .to(xTokens.scalar_type());
    if (!config_.ropeEnabled)
    {
        xTokens = xTokens + positionalEmbedding.unsqueeze(0);
        condTokens = condTokens + positionalEmbedding.unsqueeze(0);
    }

    const auto timestep = AsBatchTimesteps(t, batchSize);
    const auto timestepEmbedding = TimestepEmbedding(
                                       timestep * config_.timestepScale,
                                       config_.timestepEmbedDim,
                                       config_.maxPeriod)
                                       .to(xTokens.scalar_type());
    auto timeContext = RunContextMlp(timeMlp, timestepEmbedding);

    if (mixStyleMlp && mixStyle.defined())
    {
        RequireShape(
            mixStyle,
            {batchSize, config_.mixStyleDim},
            "mix_style");
        const auto centered =
            mixStyle.to(zt.device(), xTokens.scalar_type()) * 2.0 - 1.0;
        auto mixStyleContext = RunContextMlp(mixStyleMlp, centered);
        if (mixStyleMask.defined())
        {
            RequireShape(mixStyleMask, {batchSize}, "mix_style_mask");
            mixStyleContext = mixStyleContext *
                              mixStyleMask
                                  .to(zt.device(), xTokens.scalar_type())
                                  .unsqueeze(1);
        }
        timeContext = timeContext + mixStyleContext;
    }
    if (amplitudeGainMlp && amplitudeGain.defined())
    {
        const auto gainInput = amplitudeGain
                                   .to(zt.device(), xTokens.scalar_type())
                                   .reshape({batchSize, 1});
        timeContext = timeContext + RunContextMlp(amplitudeGainMlp, gainInput);
    }

    const int64_t memoryCount = config_.numMemoryTokens;
    torch::Tensor memOut;
    torch::Tensor xAll;
    torch::Tensor padMaskX;
    torch::Tensor keepMaskX;
    if (memoryCount > 0)
    {
        auto memory = memInput;
        if (!memory.defined())
        {
            memory = InitMemory(batchSize, zt.device(), xTokens.scalar_type());
        }
        RequireShape(
            memory,
            {batchSize, memoryCount, config_.hiddenDim},
            "mem");
        xAll = torch::cat({memory, xTokens}, 1);
        if (framePadMask.defined())
        {
            const auto memPad = torch::zeros(
                {batchSize, memoryCount},
                torch::TensorOptions().device(zt.device()).dtype(torch::kBool));
            const auto memKeep = torch::ones(
                {batchSize, memoryCount},
                torch::TensorOptions().device(zt.device()).dtype(torch::kBool));
            padMaskX = torch::cat({memPad, framePadMask}, 1);
            keepMaskX = torch::cat({memKeep, frameKeepMask}, 1);
        }
    }
    else
    {
        xAll = xTokens;
        padMaskX = framePadMask;
        keepMaskX = frameKeepMask;
    }

    auto [ropeX, ropeFrames] = RotaryEmbeddings(
        numFrames,
        memoryCount,
        config_.hiddenDim / config_.numHeads,
        zt.device());
    for (const auto& blockBase : *blocks)
    {
        const auto block =
            std::dynamic_pointer_cast<WaveformDiTTransformerBlockImpl>(blockBase);
        TORCH_CHECK(block, "blocks contains an unexpected module type");
        xAll = block->forward(
            xAll,
            condTokens,
            timeContext,
            padMaskX,
            framePadMask,
            keepMaskX,
            ropeX,
            ropeFrames);
    }

    if (memoryCount > 0)
    {
        memOut = xAll.slice(1, 0, memoryCount).contiguous();
        xTokens = xAll.slice(1, memoryCount).contiguous();
    }
    else
    {
        xTokens = xAll;
    }

    const auto finalContext = condTokens + timeContext.unsqueeze(1);
    auto cleanTokens = finalOutput->forward(xTokens, finalContext);
    cleanTokens = RefineWaveform(
        zt,
        zCond,
        xTokens,
        timeContext,
        memOut,
        positionalEmbedding,
        cleanTokens,
        framePadMask,
        frameKeepMask,
        ropeX,
        ropeFrames);
    if (frameKeepMask.defined())
    {
        cleanTokens = cleanTokens *
                      frameKeepMask.to(cleanTokens.scalar_type()).unsqueeze(-1);
    }

    const auto cleanPrediction = cleanTokens
                                     .reshape(
                                         {batchSize,
                                          numFrames,
                                          config_.targetChannels,
                                          config_.patchSize})
                                     .permute({0, 2, 3, 1})
                                     .contiguous();
    return {cleanPrediction, memOut};
}

} // namespace s2s::model
