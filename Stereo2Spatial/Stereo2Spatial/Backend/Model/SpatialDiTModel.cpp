#include "Backend/Model/SpatialDiTModel.h"

#include <ATen/ops/_native_multi_head_attention.h>
#include <ATen/ops/constant_pad_nd.h>
#include <ATen/ops/linear.h>
#include <ATen/ops/scaled_dot_product_attention.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace s2s::model
{

namespace
{

torch::Tensor ModulateTime(
    const torch::Tensor& x,
    const torch::Tensor& scale,
    const torch::Tensor& shift)
{
    return x * (1.0 + scale.unsqueeze(1)) + shift.unsqueeze(1);
}

torch::Tensor ModulateFilm(
    const torch::Tensor& x,
    const torch::Tensor& scale,
    const torch::Tensor& shift)
{
    return x * (1.0 + scale) + shift;
}

std::vector<torch::Tensor> SplitChunks(const torch::Tensor& tensor, int64_t count)
{
    return tensor.chunk(count, -1);
}

torch::Tensor ApplyLinearOp(
    const torch::Tensor& input,
    const torch::nn::Linear& linear)
{
    return at::linear(input, linear->weight, linear->bias);
}

std::tuple<torch::Tensor, torch::Tensor> RunNativeSelfAttention(
    const torch::nn::MultiheadAttention& attention,
    const torch::Tensor& tokens,
    const torch::Tensor& keyPaddingMask)
{
    std::optional<torch::Tensor> mergedMask = std::nullopt;
    std::optional<int64_t> maskType = std::nullopt;
    if (keyPaddingMask.defined())
    {
        mergedMask = keyPaddingMask;
        maskType = 1;
    }

    return at::_native_multi_head_attention(
        tokens,
        tokens,
        tokens,
        attention->options.embed_dim(),
        attention->options.num_heads(),
        attention->in_proj_weight,
        attention->in_proj_bias,
        attention->out_proj->weight,
        attention->out_proj->bias,
        mergedMask,
        false,
        true,
        maskType);
}

std::tuple<torch::Tensor, torch::Tensor> RunAttentionFunctionalPath(
    const torch::nn::MultiheadAttention& attention,
    const torch::Tensor& query,
    const torch::Tensor& key,
    const torch::Tensor& value,
    const torch::Tensor& keyPaddingMask)
{
    TORCH_CHECK(attention->_qkv_same_embed_dim, "Only shared qkv embed dim is supported");
    TORCH_CHECK(!attention->bias_k.defined(), "bias_k is not supported");
    TORCH_CHECK(!attention->bias_v.defined(), "bias_v is not supported");
    TORCH_CHECK(!attention->options.add_zero_attn(), "add_zero_attn is not supported");

    const auto querySizes = query.sizes();
    TORCH_CHECK(querySizes.size() == 3, "query must be [T, B, H]");
    TORCH_CHECK(key.sizes() == value.sizes(), "key and value shapes must match");

    const int64_t tgtLen = querySizes[0];
    const int64_t batchSize = querySizes[1];
    const int64_t embedDim = querySizes[2];
    const int64_t numHeads = attention->options.num_heads();
    const int64_t headDim = embedDim / numHeads;
    TORCH_CHECK(headDim * numHeads == embedDim, "embed_dim must be divisible by num_heads");

    torch::Tensor q;
    torch::Tensor k;
    torch::Tensor v;
    if (torch::equal(query, key) && torch::equal(key, value))
    {
        torch::Tensor proj = at::linear(query, attention->in_proj_weight, attention->in_proj_bias);
        proj = proj.unflatten(-1, {3, embedDim})
                   .unsqueeze(0)
                   .transpose(0, -2)
                   .squeeze(-2)
                   .contiguous();
        q = proj.select(0, 0);
        k = proj.select(0, 1);
        v = proj.select(0, 2);
    }
    else if (torch::equal(key, value))
    {
        torch::Tensor inProjBias = attention->in_proj_bias;
        torch::Tensor qWeight = attention->in_proj_weight.slice(0, 0, embedDim);
        torch::Tensor qBias = inProjBias.defined() ? inProjBias.slice(0, 0, embedDim) : torch::Tensor();
        q = at::linear(query, qWeight, qBias);

        torch::Tensor kvWeight = attention->in_proj_weight.slice(0, embedDim);
        torch::Tensor kvBias = inProjBias.defined() ? inProjBias.slice(0, embedDim) : torch::Tensor();
        torch::Tensor kvProj = at::linear(key, kvWeight, kvBias);
        kvProj = kvProj.unflatten(-1, {2, embedDim})
                     .unsqueeze(0)
                     .transpose(0, -2)
                     .squeeze(-2)
                     .contiguous();
        k = kvProj.select(0, 0);
        v = kvProj.select(0, 1);
    }
    else
    {
        torch::Tensor inProjBias = attention->in_proj_bias;
        torch::Tensor qWeight = attention->in_proj_weight.slice(0, 0, embedDim);
        torch::Tensor qBias = inProjBias.defined() ? inProjBias.slice(0, 0, embedDim) : torch::Tensor();
        q = at::linear(query, qWeight, qBias);

        torch::Tensor kWeight = attention->in_proj_weight.slice(0, embedDim, embedDim * 2);
        torch::Tensor kBias = inProjBias.defined()
                                  ? inProjBias.slice(0, embedDim, embedDim * 2)
                                  : torch::Tensor();
        k = at::linear(key, kWeight, kBias);

        torch::Tensor vWeight = attention->in_proj_weight.slice(0, embedDim * 2);
        torch::Tensor vBias = inProjBias.defined()
                                  ? inProjBias.slice(0, embedDim * 2)
                                  : torch::Tensor();
        v = at::linear(value, vWeight, vBias);
    }

    q = q.contiguous().view({tgtLen, batchSize * numHeads, headDim}).transpose(0, 1);
    k = k.contiguous().view({key.size(0), batchSize * numHeads, headDim}).transpose(0, 1);
    v = v.contiguous().view({value.size(0), batchSize * numHeads, headDim}).transpose(0, 1);

    const int64_t srcLen = k.size(1);
    std::optional<torch::Tensor> attnMask = std::nullopt;
    if (keyPaddingMask.defined())
    {
        TORCH_CHECK(keyPaddingMask.size(0) == batchSize, "key padding mask batch mismatch");
        TORCH_CHECK(keyPaddingMask.size(1) == srcLen, "key padding mask source mismatch");

        torch::Tensor canonicalMask = keyPaddingMask;
        TORCH_CHECK(
            canonicalMask.dtype() == torch::kBool || torch::is_floating_point(canonicalMask),
            "key padding mask must be bool or floating point");
        if (!torch::is_floating_point(canonicalMask))
        {
            canonicalMask = torch::zeros_like(
                canonicalMask,
                torch::TensorOptions().device(query.device()).dtype(query.dtype()));
            canonicalMask.masked_fill_(
                keyPaddingMask,
                -std::numeric_limits<float>::infinity());
        }

        canonicalMask = canonicalMask
                            .view({batchSize, 1, 1, srcLen})
                            .expand({batchSize, numHeads, 1, srcLen})
                            .reshape({batchSize * numHeads, 1, srcLen});
        canonicalMask = canonicalMask.view({batchSize, numHeads, -1, srcLen});
        attnMask = canonicalMask;
    }

    q = q.view({batchSize, numHeads, tgtLen, headDim});
    k = k.view({batchSize, numHeads, srcLen, headDim});
    v = v.view({batchSize, numHeads, srcLen, headDim});

    torch::Tensor attnOutput =
        at::scaled_dot_product_attention(q, k, v, attnMask, 0.0, false);
    attnOutput =
        attnOutput.permute({2, 0, 1, 3}).contiguous().view({batchSize * tgtLen, embedDim});
    attnOutput = at::linear(attnOutput, attention->out_proj->weight, attention->out_proj->bias);
    attnOutput = attnOutput.view({tgtLen, batchSize, attnOutput.size(1)});
    return {attnOutput, torch::Tensor()};
}

void RequireShape2d(
    const torch::Tensor& tensor,
    const int64_t dim0,
    const int64_t dim1,
    const char* name)
{
    TORCH_CHECK(tensor.dim() == 2, name, " must be rank 2");
    TORCH_CHECK(tensor.size(0) == dim0, name, " dim 0 mismatch");
    TORCH_CHECK(tensor.size(1) == dim1, name, " dim 1 mismatch");
}

void RequireShape3d(
    const torch::Tensor& tensor,
    const int64_t dim0,
    const int64_t dim1,
    const int64_t dim2,
    const char* name)
{
    TORCH_CHECK(tensor.dim() == 3, name, " must be rank 3");
    TORCH_CHECK(tensor.size(0) == dim0, name, " dim 0 mismatch");
    TORCH_CHECK(tensor.size(1) == dim1, name, " dim 1 mismatch");
    TORCH_CHECK(tensor.size(2) == dim2, name, " dim 2 mismatch");
}

} // namespace

torch::Tensor TimestepEmbedding(
    const torch::Tensor& timesteps,
    const int64_t dim,
    const double maxPeriod)
{
    TORCH_CHECK(timesteps.dim() == 1, "timesteps must have shape [B]");

    const int64_t half = dim / 2;
    auto exponent = -std::log(maxPeriod) * torch::arange(
                                               0,
                                               half,
                                               torch::TensorOptions().device(timesteps.device()).dtype(torch::kFloat32));
    exponent = exponent / std::max<int64_t>(half, 1);
    const torch::Tensor freqs = torch::exp(exponent);
    const torch::Tensor args = timesteps.to(torch::kFloat32).unsqueeze(1) * freqs.unsqueeze(0);
    torch::Tensor emb = torch::cat({torch::cos(args), torch::sin(args)}, -1);
    if (dim % 2 == 1)
    {
        emb = torch::cat({emb, torch::zeros_like(emb.slice(1, 0, 1))}, -1);
    }
    return emb;
}

torch::Tensor PositionalEmbedding1d(
    const int64_t length,
    const int64_t dim,
    const torch::Device& device,
    const double maxPeriod)
{
    const torch::Tensor pos = torch::arange(
        length,
        torch::TensorOptions().device(device).dtype(torch::kFloat32));
    const int64_t half = dim / 2;
    auto exponent = -std::log(maxPeriod) * torch::arange(
                                               0,
                                               half,
                                               torch::TensorOptions().device(device).dtype(torch::kFloat32));
    exponent = exponent / std::max<int64_t>(half, 1);
    const torch::Tensor freqs = torch::exp(exponent);
    const torch::Tensor args = pos.unsqueeze(1) * freqs.unsqueeze(0);
    torch::Tensor emb = torch::cat({torch::cos(args), torch::sin(args)}, -1);
    if (dim % 2 == 1)
    {
        emb = torch::cat({emb, torch::zeros_like(emb.slice(1, 0, 1))}, -1);
    }
    return emb;
}

RMSNormImpl::RMSNormImpl(const int64_t dim, const double eps)
    : eps_(eps)
{
    weight = register_parameter(
        "weight",
        torch::ones({dim}, torch::TensorOptions().dtype(torch::kFloat32)));
}

torch::Tensor RMSNormImpl::forward(const torch::Tensor& x)
{
    const torch::Tensor xFp32 = x.to(torch::kFloat32);
    const torch::Tensor invRms =
        torch::rsqrt(xFp32.pow(2).mean(-1, true).add(eps_));
    torch::Tensor out = xFp32 * invRms;
    out = out * weight.to(torch::kFloat32);
    return out.to(x.dtype());
}

TransformerBlockImpl::TransformerBlockImpl(
    const int64_t hiddenDim,
    const int64_t numHeads,
    const double mlpRatio)
{
    const int64_t mlpHidden = static_cast<int64_t>(hiddenDim * mlpRatio);

    norm1 = register_module("norm1", RMSNorm(hiddenDim));
    selfAttn = register_module(
        "self_attn",
        torch::nn::MultiheadAttention(torch::nn::MultiheadAttentionOptions(hiddenDim, numHeads)));

    norm2 = register_module("norm2", RMSNorm(hiddenDim));
    crossAttn = register_module(
        "cross_attn",
        torch::nn::MultiheadAttention(torch::nn::MultiheadAttentionOptions(hiddenDim, numHeads)));

    norm3 = register_module("norm3", RMSNorm(hiddenDim));
    mlp = register_module(
        "mlp",
        torch::nn::Sequential(
            torch::nn::Linear(hiddenDim, mlpHidden),
            torch::nn::GELU(),
            torch::nn::Linear(mlpHidden, hiddenDim)));

    timeMod = register_module("time_mod", torch::nn::Linear(hiddenDim, hiddenDim * 6));
    condMod = register_module("cond_mod", torch::nn::Linear(hiddenDim, hiddenDim * 6));
    condKvNorm = register_module("cond_kv_norm", RMSNorm(hiddenDim));
}

torch::Tensor TransformerBlockImpl::forward(
    const torch::Tensor& xTokens,
    const torch::Tensor& condTokens,
    const torch::Tensor& timeContext,
    const torch::Tensor& padMaskX,
    const torch::Tensor& padMaskCond,
    const torch::Tensor& keepMaskX)
{
    auto x = xTokens;

    const std::vector<torch::Tensor> timeChunks =
        SplitChunks(ApplyLinearOp(timeContext, timeMod), 6);
    TORCH_CHECK(timeChunks.size() == 6, "time_mod must split into 6 chunks");

    torch::Tensor condModulated = ApplyLinearOp(condTokens, condMod);
    const int64_t memLen = std::max<int64_t>(0, xTokens.size(1) - condTokens.size(1));
    if (memLen > 0)
    {
        condModulated = at::constant_pad_nd(condModulated, {0, 0, memLen, 0}, 0.0);
    }
    const std::vector<torch::Tensor> condChunks = SplitChunks(condModulated, 6);
    TORCH_CHECK(condChunks.size() == 6, "cond_mod must split into 6 chunks");

    torch::Tensor h = norm1->forward(x);
    h = ModulateTime(h, timeChunks[0], timeChunks[1]);
    h = ModulateFilm(h, condChunks[0], condChunks[1]);
    const auto selfResult = RunNativeSelfAttention(
        selfAttn,
        h,
        padMaskX.defined() ? padMaskX.clone() : torch::Tensor());
    x = x + std::get<0>(selfResult);

    torch::Tensor q = norm2->forward(x);
    q = ModulateTime(q, timeChunks[2], timeChunks[3]);
    q = ModulateFilm(q, condChunks[2], condChunks[3]);
    const torch::Tensor kv = condKvNorm->forward(condTokens);
    const torch::Tensor qSequenceMajor = q.transpose(0, 1);
    const torch::Tensor kvSequenceMajor = kv.transpose(0, 1);
    const auto crossResult = RunAttentionFunctionalPath(
        crossAttn,
        qSequenceMajor,
        kvSequenceMajor,
        kvSequenceMajor,
        padMaskCond.defined() ? padMaskCond.clone() : torch::Tensor());
    x = x + std::get<0>(crossResult).transpose(0, 1);

    h = norm3->forward(x);
    h = ModulateTime(h, timeChunks[4], timeChunks[5]);
    h = ModulateFilm(h, condChunks[4], condChunks[5]);
    const auto mlpLinear1 = mlp->ptr<torch::nn::LinearImpl>(0);
    const auto mlpActivation = mlp->ptr<torch::nn::GELUImpl>(1);
    const auto mlpLinear2 = mlp->ptr<torch::nn::LinearImpl>(2);
    h = at::linear(h, mlpLinear1->weight, mlpLinear1->bias);
    h = mlpActivation->forward(h);
    h = at::linear(h, mlpLinear2->weight, mlpLinear2->bias);
    x = x + h;

    if (keepMaskX.defined())
    {
        x = x * keepMaskX.to(x.dtype()).unsqueeze(-1);
    }
    return x;
}

SpatialDiTImpl::SpatialDiTImpl(const SpatialDiTConfig& config)
    : config_(config)
{
    const int64_t targetTokenDim =
        static_cast<int64_t>(config_.targetChannels) * config_.latentDim;
    const int64_t condTokenDim =
        static_cast<int64_t>(config_.condChannels) * config_.latentDim;

    targetIn = register_module("target_in", torch::nn::Linear(targetTokenDim, config_.hiddenDim));
    condIn = register_module("cond_in", torch::nn::Linear(condTokenDim, config_.hiddenDim));
    timeMlp = register_module(
        "time_mlp",
        torch::nn::Sequential(
            torch::nn::Linear(config_.timestepEmbedDim, config_.hiddenDim * 4),
            torch::nn::SiLU(),
            torch::nn::Linear(config_.hiddenDim * 4, config_.hiddenDim)));

    register_module("blocks", blocks);
    for (int layerIndex = 0; layerIndex < config_.numLayers; ++layerIndex)
    {
        blocks->push_back(
            TransformerBlock(
                config_.hiddenDim,
                config_.numHeads,
                config_.mlpRatio));
    }

    finalNorm = register_module("final_norm", RMSNorm(config_.hiddenDim));
    finalProj = register_module("final_proj", torch::nn::Linear(config_.hiddenDim, targetTokenDim));

    if (config_.numMemoryTokens > 0)
    {
        memInit = register_parameter(
            "mem_init",
            torch::randn({config_.numMemoryTokens, config_.hiddenDim}) * 0.02);
    }
}

torch::Tensor SpatialDiTImpl::InitMemory(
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

torch::Tensor SpatialDiTImpl::forward(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mem)
{
    return std::get<0>(ForwardImpl(zt, t, zCond, validMask, mem));
}

std::tuple<torch::Tensor, torch::Tensor> SpatialDiTImpl::ForwardWithMemory(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mem)
{
    return ForwardImpl(zt, t, zCond, validMask, mem);
}

std::tuple<torch::Tensor, torch::Tensor> SpatialDiTImpl::ForwardImpl(
    const torch::Tensor& zt,
    const torch::Tensor& t,
    const torch::Tensor& zCond,
    const torch::Tensor& validMask,
    const torch::Tensor& mem)
{
    TORCH_CHECK(zt.dim() == 4, "zt must be [B, C, D, T]");
    TORCH_CHECK(zCond.dim() == 4, "z_cond must be [B, C, D, T]");

    const int64_t batchSize = zt.size(0);
    const int64_t targetChannels = zt.size(1);
    const int64_t latentDim = zt.size(2);
    const int64_t numFrames = zt.size(3);

    TORCH_CHECK(targetChannels == config_.targetChannels, "Unexpected target channel count");
    TORCH_CHECK(latentDim == config_.latentDim, "Unexpected latent dim");
    TORCH_CHECK(zCond.size(0) == batchSize, "z_cond batch mismatch");
    TORCH_CHECK(zCond.size(3) == numFrames, "z_cond frame mismatch");
    TORCH_CHECK(zCond.size(1) == config_.condChannels, "Unexpected cond channel count");
    TORCH_CHECK(zCond.size(2) == config_.latentDim, "Unexpected cond latent dim");

    torch::Tensor frameKeepMask;
    torch::Tensor framePadMask;
    if (validMask.defined())
    {
        RequireShape2d(validMask, batchSize, numFrames, "valid_mask");
        frameKeepMask = validMask.to(torch::kBool).clone();
        framePadMask = torch::logical_not(frameKeepMask);
    }

    torch::Tensor xTokens =
        zt.permute({0, 3, 1, 2}).reshape({batchSize, numFrames, -1});
    torch::Tensor condTokens =
        zCond.permute({0, 3, 1, 2}).reshape({batchSize, numFrames, -1});

    xTokens = ApplyLinearOp(xTokens, targetIn);
    condTokens = ApplyLinearOp(condTokens, condIn);

    const torch::Tensor pos = PositionalEmbedding1d(
                                  numFrames,
                                  config_.hiddenDim,
                                  zt.device(),
                                  config_.maxPeriod)
                                  .to(xTokens.dtype());
    xTokens = xTokens + pos.unsqueeze(0);
    condTokens = condTokens + pos.unsqueeze(0);

    const torch::Tensor tBatch = AsBatchTimesteps(t, batchSize);
    const torch::Tensor timeEmbedding = TimestepEmbedding(
                                            tBatch * config_.timestepScale,
                                            config_.timestepEmbedDim,
                                            config_.maxPeriod)
                                            .to(xTokens.dtype());
    const auto timeLinear1 = timeMlp->ptr<torch::nn::LinearImpl>(0);
    const auto timeActivation = timeMlp->ptr<torch::nn::SiLUImpl>(1);
    const auto timeLinear2 = timeMlp->ptr<torch::nn::LinearImpl>(2);
    torch::Tensor timeContext = at::linear(timeEmbedding, timeLinear1->weight, timeLinear1->bias);
    timeContext = timeActivation->forward(timeContext);
    timeContext = at::linear(timeContext, timeLinear2->weight, timeLinear2->bias);

    torch::Tensor xAll;
    torch::Tensor padMaskX;
    torch::Tensor keepMaskX;
    torch::Tensor memOut;

    if (config_.numMemoryTokens > 0)
    {
        torch::Tensor memTensor = mem;
        if (!memTensor.defined())
        {
            memTensor = InitMemory(batchSize, zt.device(), xTokens.scalar_type());
        }
        TORCH_CHECK(memTensor.defined(), "Memory tokens were requested but not initialized");
        RequireShape3d(
            memTensor,
            batchSize,
            config_.numMemoryTokens,
            config_.hiddenDim,
            "mem");

        xAll = torch::cat({memTensor, xTokens}, 1);
        if (framePadMask.defined())
        {
            const torch::Tensor memPad = torch::zeros(
                {batchSize, config_.numMemoryTokens},
                torch::TensorOptions().device(zt.device()).dtype(torch::kBool));
            const torch::Tensor memKeep = torch::ones(
                {batchSize, config_.numMemoryTokens},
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

    for (const auto& blockBase : *blocks)
    {
        const auto block =
            std::dynamic_pointer_cast<TransformerBlockImpl>(blockBase);
        if (!block)
        {
            throw std::runtime_error("ModuleList entry is not a TransformerBlockImpl");
        }
        xAll = block->forward(
            xAll,
            condTokens,
            timeContext,
            padMaskX,
            framePadMask,
            keepMaskX);
    }

    if (config_.numMemoryTokens > 0)
    {
        memOut = xAll.slice(1, 0, config_.numMemoryTokens).contiguous();
        xTokens = xAll.slice(1, config_.numMemoryTokens).contiguous();
    }
    else
    {
        xTokens = xAll;
    }

    torch::Tensor velocityTokens = at::linear(
        finalNorm->forward(xTokens),
        finalProj->weight,
        finalProj->bias);
    if (frameKeepMask.defined())
    {
        velocityTokens =
            velocityTokens * frameKeepMask.to(velocityTokens.dtype()).unsqueeze(-1);
    }

    const torch::Tensor velocity = velocityTokens
                                       .reshape({batchSize, numFrames, config_.targetChannels, config_.latentDim})
                                       .permute({0, 2, 3, 1})
                                       .contiguous();
    return {velocity, memOut};
}

torch::Tensor SpatialDiTImpl::AsBatchTimesteps(
    const torch::Tensor& t,
    const int64_t batchSize) const
{
    if (t.dim() == 0)
    {
        return t.view({1}).repeat({batchSize});
    }
    if (t.dim() == 1)
    {
        TORCH_CHECK(t.size(0) == batchSize, "Timestep batch mismatch");
        return t;
    }

    TORCH_CHECK(t.size(0) == batchSize, "Timestep batch mismatch");
    return t.reshape({batchSize, -1}).select(1, 0);
}

} // namespace s2s::model
