#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace s2s::model
{

enum class SpatialModelArchitecture : uint8_t
{
    Waveform,
    LegacyVae,
};

enum class SpatialOutputMode : uint8_t
{
    DirectBinaural,
    SpeakerLayout,
};

[[nodiscard]] std::string_view SpatialModelArchitectureId(
    SpatialModelArchitecture architecture) noexcept;
[[nodiscard]] std::string_view SpatialOutputModeId(SpatialOutputMode outputMode) noexcept;
[[nodiscard]] bool SpatialModelRequiresVae(SpatialModelArchitecture architecture) noexcept;

struct SpatialDiTConfig
{
    SpatialModelArchitecture architecture = SpatialModelArchitecture::Waveform;
    int targetChannels = 0;
    int condChannels = 0;
    int patchSize = 0;
    int latentDim = 0;
    int hiddenDim = 0;
    int numLayers = 0;
    int numHeads = 0;
    double mlpRatio = 0.0;
    double dropout = 0.0;
    int timestepEmbedDim = 0;
    double timestepScale = 0.0;
    double maxPeriod = 0.0;
    int numMemoryTokens = 0;
    int mixStyleDim = 0;
    bool amplitudeGainConditioning = false;
    int waveformLevelDepth = 0;
    int waveformMicroPatchSize = 16;
    int waveformHiddenDim = 16;
    int waveformNumHeads = 0;
    double waveformMlpRatio = 2.0;
    int finalOutputKernelSize = 7;
    bool finalOutputZeroInit = false;
    bool ropeEnabled = true;
    double ropeTheta = 10000.0;
    bool activationCheckpointing = false;
};

struct SpatialInferenceConfig
{
    int sampleRate = 0;
    double chunkSeconds = 10.0;
    double overlapSeconds = 2.0;
    std::string solver = "auto";
    int solverSteps = 64;
    double solverRtol = 1.0e-5;
    double solverAtol = 1.0e-5;
    std::string samplingOrder = "timestep_major";
    int64_t seed = 1337;
    bool flowOneStep = false;
    std::string flowOneStepInput = "zeros";
};

struct SpatialAmplitudeLiftConfig
{
    bool enabled = false;
    std::string mode = "rms";
    std::string reference = "source";
    double targetRms = 0.33;
    double scale = 3.0;
    std::optional<double> clipValue = 4.0;
    double gainPower = 1.0;
    std::optional<double> gainMinValue;
    bool waveformClamp = true;
    double peakLimit = 1.0;
    double peakRescaleMinRms = 0.3;
    double outputLufs = -23.0;
    double eps = 1.0e-8;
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
    SpatialOutputMode outputMode = SpatialOutputMode::SpeakerLayout;
    bool requiresVae = false;
    SpatialDiTConfig model;
    SpatialInferenceConfig inference;
    SpatialAmplitudeLiftConfig amplitudeLift;
};

SpatialBundleRuntimeConfig LoadSpatialBundleRuntimeConfig(const std::string& bundlePath);

} // namespace s2s::model
