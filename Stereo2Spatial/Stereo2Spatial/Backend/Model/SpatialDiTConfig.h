#pragma once

#include <string>
#include <vector>

namespace s2s::model
{

struct SpatialDiTConfig
{
    int targetChannels = 0;
    int condChannels = 0;
    int latentDim = 0;
    int hiddenDim = 0;
    int numLayers = 0;
    int numHeads = 0;
    double mlpRatio = 0.0;
    int timestepEmbedDim = 0;
    double timestepScale = 0.0;
    double maxPeriod = 0.0;
    int numMemoryTokens = 0;
};

struct SpatialBundleRuntimeConfig
{
    std::string bundleRoot;
    std::string modelWeightsPath;
    std::string vaeConfigPath;
    std::string vaeWeightsPath;
    std::string channelLayout;
    std::vector<std::string> channelOrder;
    int sampleRate = 0;
    double latentFps = 0.0;
    SpatialDiTConfig model;
};

SpatialBundleRuntimeConfig LoadSpatialBundleRuntimeConfig(const std::string& bundlePath);

} // namespace s2s::model
