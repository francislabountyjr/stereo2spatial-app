#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace s2s::model
{

struct EarVaeEncoderConfig
{
    int64_t inChannels = 0;
    int64_t channels = 0;
    int64_t latentDim = 0;
    std::vector<int64_t> cMults;
    std::vector<int64_t> strides;
    bool useSnake = false;
    bool antialiasActivation = false;
    bool bias = true;
};

struct EarVaeDecoderConfig
{
    int64_t outChannels = 0;
    int64_t channels = 0;
    int64_t latentDim = 0;
    std::vector<int64_t> cMults;
    std::vector<int64_t> strides;
    bool useSnake = false;
    bool antialiasActivation = false;
    bool useNearestUpsample = false;
    bool finalTanh = true;
    bool bias = true;
};

struct EarVaeModelConfig
{
    int64_t latentDim = 0;
    int64_t downsamplingRatio = 0;
    int64_t ioChannels = 0;
    bool transformerConfigured = false;
    bool transformerEnabled = false;
    int64_t transformerDepth = 0;
    int64_t transformerDimHeads = 0;
    bool transformerRotaryPosEmb = false;
    EarVaeEncoderConfig encoder;
    EarVaeDecoderConfig decoder;
};

struct EarVaeRuntimeConfig
{
    std::string bundleRoot;
    std::string vaeConfigPath;
    std::string vaeWeightsPath;
    EarVaeModelConfig model;
};

EarVaeRuntimeConfig LoadEarVaeRuntimeConfig(const std::string& bundlePath);

} // namespace s2s::model
