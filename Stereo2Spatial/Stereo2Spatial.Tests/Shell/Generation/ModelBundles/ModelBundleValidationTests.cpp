#include "TestSupport.h"

#include "Backend/Model/SpatialDiTConfig.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <CppUnitTest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include <winrt/base.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

constexpr std::string_view kInvalidSpatialConfig = R"({
  "model_type": "spatial_dit",
  "architectures": ["SpatialDiT"]
})";

constexpr std::string_view kValidWaveformConfig = R"({
  "bundle_kind": "stereo2spatial_inference_bundle",
  "bundle_schema_version": 1,
  "model_type": "spatial_dit",
  "architectures": ["SpatialDiT"],
  "architecture": "waveform",
  "sample_rate": 24000,
  "output_kind": "direct_binaural",
  "channel_layout": "stereo",
  "channel_order": ["FL", "FR"],
  "target_channels": 2,
  "cond_channels": 2,
  "patch_size": 1024,
  "hidden_dim": 512,
  "num_layers": 8,
  "num_heads": 8,
  "mlp_ratio": 4.0,
  "dropout": 0.0,
  "timestep_embed_dim": 512,
  "timestep_scale": 1000.0,
  "max_period": 10000.0,
  "num_memory_tokens": 8,
  "mix_style_dim": 10,
  "amplitude_gain_conditioning": true,
  "waveform_level_depth": 2,
  "waveform_micro_patch_size": 16,
  "waveform_hidden_dim": 16,
  "waveform_num_heads": 8,
  "waveform_mlp_ratio": 2.0,
  "final_output_kernel_size": 7,
  "final_output_zero_init": false,
  "rope_enabled": true,
  "rope_theta": 10000.0,
  "amplitude_lift_enabled": true,
  "amplitude_lift_mode": "rms",
  "amplitude_lift_reference": "source",
  "amplitude_lift_target_rms": 0.25,
  "amplitude_lift_scale": 2.5,
  "amplitude_lift_clip_value": 3.5,
  "amplitude_lift_gain_power": 0.75,
  "amplitude_lift_gain_min_value": 0.2,
  "amplitude_lift_waveform_clamp": false,
  "amplitude_lift_peak_limit": 0.9,
  "amplitude_lift_peak_rescale_min_rms": 0.2,
  "amplitude_lift_output_lufs": -18.0,
  "amplitude_lift_eps": 0.0000001,
  "inference": {
    "sample_rate": 24000,
    "chunk_seconds": 12.0,
    "overlap_seconds": 4.0,
    "solver": "res6s",
    "solver_steps": 10,
    "sampling_order": "window-major",
    "seed": 99,
    "flow_one_step": true,
    "flow_one_step_input": "cond"
  }
})";

void EnsureWaveformBundle(
    fs::path const& bundleRoot,
    std::string_view configText = kValidWaveformConfig)
{
    Stereo2Spatial::Tests::EnsureFile(bundleRoot / L"config.json", configText);
    Stereo2Spatial::Tests::EnsureFile(bundleRoot / L"model.safetensors", "weights");
}

nlohmann::json ParseIdentityPayload(Stereo2Spatial::ModelBundleIdentity const& identity)
{
    return nlohmann::json::parse(
        winrt::to_string(winrt::hstring(identity.provenanceValue)));
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ModelBundleValidationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ValidateModelBundleClassifiesReadyIncompleteAndInvalidBundles)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(LegacyBundleFallbackExposesCanonicalCapabilitiesAndInferenceDefaults)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                BEGIN_TEST_METHOD_ATTRIBUTE(WaveformBundleWithoutVaeExposesDirectBinauralCapabilities)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            BEGIN_TEST_METHOD_ATTRIBUTE(ValidateModelBundleRejectsInvalidWaveformDimensionsAndChannelOrder)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ValidateModelBundleRejectsUnsupportedOutputAndAmplitudeBoundaries)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(LegacyBundleRequiresVaeFilesButWaveformIdentityDoesNot)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(CaptureModelBundleIdentityClassifiesLocalBundlesAsUnverifiedSnapshots)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ValidateModelBundleClassifiesReadyIncompleteAndInvalidBundles){
                                                                                                TemporaryDirectory temp(L"model_bundle_validation");
auto const readyBundle = temp.Path() / L"ReadyBundle";
auto const incompleteBundle = temp.Path() / L"IncompleteBundle";
auto const invalidBundle = temp.Path() / L"InvalidBundle";

EnsureValidModelBundle(readyBundle);

EnsureValidModelBundle(incompleteBundle);
fs::remove(incompleteBundle / L"model.safetensors");

EnsureValidModelBundle(invalidBundle);
EnsureFile(invalidBundle / L"config.json", kInvalidSpatialConfig);

auto const readyResult = ValidateModelBundle(readyBundle);
Assert::IsTrue(readyResult.isValid);
Assert::AreEqual(L"Validated", readyResult.status.c_str());
Assert::AreEqual(
    L"Validated bundle structure; runtime load verifies compatibility.",
    readyResult.summary.c_str());

auto const incompleteResult = ValidateModelBundle(incompleteBundle);
Assert::IsFalse(incompleteResult.isValid);
Assert::AreEqual(L"Incomplete", incompleteResult.status.c_str());
Assert::IsTrue(
    incompleteResult.summary.find(L"Missing required bundle file: model.safetensors") !=
        std::wstring::npos,
    L"Incomplete bundle summary did not explain the missing file.");

auto const invalidResult = ValidateModelBundle(invalidBundle);
Assert::IsFalse(invalidResult.isValid);
Assert::AreEqual(L"Invalid", invalidResult.status.c_str());
Assert::IsTrue(
    invalidResult.summary.find(L"Bundle config is missing required key '") !=
        std::wstring::npos,
    L"Invalid bundle summary did not explain the malformed config.");
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LegacyBundleFallbackExposesCanonicalCapabilitiesAndInferenceDefaults)
{
    TemporaryDirectory temp(L"legacy_bundle_contract");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto const runtimeConfig =
        s2s::model::LoadSpatialBundleRuntimeConfig(bundleRoot.string());
    Assert::IsTrue(
        runtimeConfig.model.architecture ==
        s2s::model::SpatialModelArchitecture::LegacyVae);
    Assert::IsTrue(
        s2s::model::SpatialModelArchitectureId(runtimeConfig.model.architecture) ==
        "legacy_vae");
    Assert::IsTrue(runtimeConfig.requiresVae);
    Assert::IsTrue(
        runtimeConfig.outputMode == s2s::model::SpatialOutputMode::SpeakerLayout);
    Assert::IsTrue(
        s2s::model::SpatialOutputModeId(runtimeConfig.outputMode) ==
        "speaker_layout");
    Assert::AreEqual(64, runtimeConfig.model.latentDim);
    Assert::AreEqual(64, runtimeConfig.model.patchSize);
    Assert::AreEqual(48000, runtimeConfig.inference.sampleRate);
    Assert::AreEqual(10.0, runtimeConfig.inference.chunkSeconds, 0.0001);
    Assert::AreEqual(2.0, runtimeConfig.inference.overlapSeconds, 0.0001);
    Assert::AreEqual("auto", runtimeConfig.inference.solver.c_str());
    Assert::AreEqual(64, runtimeConfig.inference.solverSteps);
    Assert::AreEqual("timestep_major", runtimeConfig.inference.samplingOrder.c_str());
    Assert::AreEqual(static_cast<int64_t>(1337), runtimeConfig.inference.seed);
    Assert::IsFalse(runtimeConfig.inference.flowOneStep);
    Assert::AreEqual("zeros", runtimeConfig.inference.flowOneStepInput.c_str());

    auto const validation = ValidateModelBundle(bundleRoot);
    Assert::IsTrue(validation.isValid);
    Assert::IsTrue(validation.capabilities.has_value());
    Assert::IsTrue(validation.capabilities->requiresVae);
    Assert::AreEqual(12, validation.capabilities->targetChannels);
    Assert::AreEqual(0, validation.capabilities->mixStyleDim);
    Assert::AreEqual(L"7.1.4", validation.capabilities->channelLayout.c_str());
    Assert::AreEqual(L"timestep_major", validation.capabilities->samplingOrder.c_str());
}

TEST_METHOD(WaveformBundleWithoutVaeExposesDirectBinauralCapabilities)
{
    TemporaryDirectory temp(L"waveform_bundle_contract");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureWaveformBundle(bundleRoot);

    auto const runtimeConfig =
        s2s::model::LoadSpatialBundleRuntimeConfig(bundleRoot.string());
    Assert::IsTrue(
        runtimeConfig.model.architecture ==
        s2s::model::SpatialModelArchitecture::Waveform);
    Assert::IsFalse(runtimeConfig.requiresVae);
    Assert::IsTrue(
        runtimeConfig.outputMode == s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::IsTrue(
        s2s::model::SpatialOutputModeId(runtimeConfig.outputMode) ==
        "direct_binaural");
    Assert::AreEqual(1024, runtimeConfig.model.patchSize);
    Assert::AreEqual(0, runtimeConfig.model.latentDim);
    Assert::AreEqual(10, runtimeConfig.model.mixStyleDim);
    Assert::IsTrue(runtimeConfig.model.amplitudeGainConditioning);
    Assert::AreEqual(2, runtimeConfig.model.waveformLevelDepth);
    Assert::AreEqual(16, runtimeConfig.model.waveformMicroPatchSize);
    Assert::AreEqual(8, runtimeConfig.model.waveformNumHeads);
    Assert::AreEqual(7, runtimeConfig.model.finalOutputKernelSize);
    Assert::AreEqual(0.0, runtimeConfig.model.dropout, 0.0001);
    Assert::AreEqual("window_major", runtimeConfig.inference.samplingOrder.c_str());
    Assert::AreEqual("res6s", runtimeConfig.inference.solver.c_str());
    Assert::AreEqual(10, runtimeConfig.inference.solverSteps);
    Assert::AreEqual(static_cast<int64_t>(99), runtimeConfig.inference.seed);
    Assert::IsTrue(runtimeConfig.inference.flowOneStep);
    Assert::AreEqual("cond", runtimeConfig.inference.flowOneStepInput.c_str());
    Assert::IsTrue(runtimeConfig.amplitudeLift.enabled);
    Assert::AreEqual("rms", runtimeConfig.amplitudeLift.mode.c_str());
    Assert::AreEqual("source", runtimeConfig.amplitudeLift.reference.c_str());
    Assert::AreEqual(0.25, runtimeConfig.amplitudeLift.targetRms, 0.0001);
    Assert::AreEqual(2.5, runtimeConfig.amplitudeLift.scale, 0.0001);
    Assert::IsTrue(runtimeConfig.amplitudeLift.clipValue.has_value());
    Assert::AreEqual(3.5, *runtimeConfig.amplitudeLift.clipValue, 0.0001);
    Assert::AreEqual(0.75, runtimeConfig.amplitudeLift.gainPower, 0.0001);
    Assert::IsTrue(runtimeConfig.amplitudeLift.gainMinValue.has_value());
    Assert::AreEqual(0.2, *runtimeConfig.amplitudeLift.gainMinValue, 0.0001);
    Assert::IsFalse(runtimeConfig.amplitudeLift.waveformClamp);
    Assert::AreEqual(0.9, runtimeConfig.amplitudeLift.peakLimit, 0.0001);
    Assert::AreEqual(0.2, runtimeConfig.amplitudeLift.peakRescaleMinRms, 0.0001);
    Assert::AreEqual(-18.0, runtimeConfig.amplitudeLift.outputLufs, 0.0001);
    Assert::AreEqual(0.0000001, runtimeConfig.amplitudeLift.eps, 0.00000001);
    Assert::IsTrue(runtimeConfig.vaeConfigPath.empty());
    Assert::IsTrue(runtimeConfig.vaeWeightsPath.empty());

    auto const validation = ValidateModelBundle(bundleRoot);
    Assert::IsTrue(validation.isValid);
    Assert::IsTrue(validation.capabilities.has_value());
    Assert::IsFalse(validation.capabilities->requiresVae);
    Assert::IsTrue(
        validation.capabilities->architecture ==
        s2s::model::SpatialModelArchitecture::Waveform);
    Assert::IsTrue(
        validation.capabilities->outputMode ==
        s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::AreEqual(2, validation.capabilities->targetChannels);
    Assert::AreEqual(10, validation.capabilities->mixStyleDim);
    Assert::AreEqual(24000, validation.capabilities->sampleRate);
    Assert::AreEqual(L"stereo", validation.capabilities->channelLayout.c_str());
    Assert::AreEqual(L"window_major", validation.capabilities->samplingOrder.c_str());
}

TEST_METHOD(ValidateModelBundleRejectsInvalidWaveformDimensionsAndChannelOrder)
{
    TemporaryDirectory temp(L"invalid_waveform_contract");

    auto mismatchedChannels = nlohmann::json::parse(kValidWaveformConfig);
    mismatchedChannels["channel_order"] = nlohmann::json::array({"FL"});
    auto const channelBundle = temp.Path() / L"ChannelMismatch";
    EnsureWaveformBundle(channelBundle, mismatchedChannels.dump());
    auto const channelResult = ValidateModelBundle(channelBundle);
    Assert::IsFalse(channelResult.isValid);
    Assert::AreEqual(L"Invalid", channelResult.status.c_str());
    Assert::IsTrue(
        channelResult.summary.find(L"channel_order did not match target_channels") !=
        std::wstring::npos);

    auto invalidDimensions = nlohmann::json::parse(kValidWaveformConfig);
    invalidDimensions["patch_size"] = 1000;
    auto const dimensionsBundle = temp.Path() / L"InvalidDimensions";
    EnsureWaveformBundle(dimensionsBundle, invalidDimensions.dump());
    auto const dimensionsResult = ValidateModelBundle(dimensionsBundle);
    Assert::IsFalse(dimensionsResult.isValid);
    Assert::AreEqual(L"Invalid", dimensionsResult.status.c_str());
    Assert::IsTrue(
        dimensionsResult.summary.find(L"hierarchical dimensions were invalid") !=
        std::wstring::npos);

    auto contradictoryOutput = nlohmann::json::parse(kValidWaveformConfig);
    contradictoryOutput["output_kind"] = "speaker_layout";
    auto const outputBundle = temp.Path() / L"ContradictoryOutput";
    EnsureWaveformBundle(outputBundle, contradictoryOutput.dump());
    auto const outputResult = ValidateModelBundle(outputBundle);
    Assert::IsFalse(outputResult.isValid);
    Assert::AreEqual(L"Invalid", outputResult.status.c_str());
    Assert::IsTrue(
        outputResult.summary.find(L"output_kind contradicted target_channels") !=
        std::wstring::npos);

    auto unsupportedSchema = nlohmann::json::parse(kValidWaveformConfig);
    unsupportedSchema["bundle_schema_version"] = 2;
    auto const schemaBundle = temp.Path() / L"UnsupportedSchema";
    EnsureWaveformBundle(schemaBundle, unsupportedSchema.dump());
    auto const schemaResult = ValidateModelBundle(schemaBundle);
    Assert::IsFalse(schemaResult.isValid);
    Assert::AreEqual(L"Invalid", schemaResult.status.c_str());
    Assert::IsTrue(
        schemaResult.summary.find(L"unsupported bundle_schema_version") !=
        std::wstring::npos);
}

TEST_METHOD(ValidateModelBundleRejectsUnsupportedOutputAndAmplitudeBoundaries)
{
    TemporaryDirectory temp(L"unsupported_output_and_amplitude_contract");

    auto unsupportedSpeakerOutput = nlohmann::json::parse(kValidWaveformConfig);
    unsupportedSpeakerOutput["target_channels"] = 6;
    unsupportedSpeakerOutput["output_kind"] = "speaker_layout";
    unsupportedSpeakerOutput["channel_layout"] = "5.1";
    unsupportedSpeakerOutput["channel_order"] =
        nlohmann::json::array({"FL", "FR", "FC", "LFE", "SL", "SR"});
    unsupportedSpeakerOutput["inference"]["flow_one_step"] = false;
    auto const unsupportedOutputBundle = temp.Path() / L"UnsupportedOutput";
    EnsureWaveformBundle(unsupportedOutputBundle, unsupportedSpeakerOutput.dump());
    auto const unsupportedOutputResult = ValidateModelBundle(unsupportedOutputBundle);
    Assert::IsFalse(unsupportedOutputResult.isValid);
    Assert::IsTrue(
        unsupportedOutputResult.summary.find(
            L"supports 2-channel direct binaural or 12-channel 7.1.4") !=
        std::wstring::npos);

    auto mismatchedInferenceRate = nlohmann::json::parse(kValidWaveformConfig);
    mismatchedInferenceRate["inference"]["sample_rate"] = 44100;
    auto const mismatchedRateBundle = temp.Path() / L"MismatchedInferenceRate";
    EnsureWaveformBundle(mismatchedRateBundle, mismatchedInferenceRate.dump());
    auto const mismatchedRateResult = ValidateModelBundle(mismatchedRateBundle);
    Assert::IsFalse(mismatchedRateResult.isValid);
    Assert::IsTrue(
        mismatchedRateResult.summary.find(L"inference defaults were invalid") !=
        std::wstring::npos);

    auto targetReferencedRms = nlohmann::json::parse(kValidWaveformConfig);
    targetReferencedRms["amplitude_lift_reference"] = "target";
    auto const targetReferenceBundle = temp.Path() / L"TargetReferencedRms";
    EnsureWaveformBundle(targetReferenceBundle, targetReferencedRms.dump());
    auto const targetReferenceResult = ValidateModelBundle(targetReferenceBundle);
    Assert::IsFalse(targetReferenceResult.isValid);
    Assert::IsTrue(
        targetReferenceResult.summary.find(L"amplitude-lift defaults were invalid") !=
        std::wstring::npos);

    auto targetReferencedWavFlow = nlohmann::json::parse(kValidWaveformConfig);
    targetReferencedWavFlow["amplitude_lift_mode"] = "wavflow";
    targetReferencedWavFlow["amplitude_lift_reference"] = "target";
    auto const wavFlowBundle = temp.Path() / L"TargetReferencedWavFlow";
    EnsureWaveformBundle(wavFlowBundle, targetReferencedWavFlow.dump());
    Assert::IsTrue(ValidateModelBundle(wavFlowBundle).isValid);

    auto const legacyBundle = temp.Path() / L"LegacyAmplitudeLift";
    EnsureValidModelBundle(legacyBundle);
    std::ifstream legacyConfigStream(legacyBundle / L"config.json");
    nlohmann::json legacyPayload;
    legacyConfigStream >> legacyPayload;
    legacyPayload["amplitude_lift_enabled"] = true;
    EnsureFile(legacyBundle / L"config.json", legacyPayload.dump());
    auto const legacyResult = ValidateModelBundle(legacyBundle);
    Assert::IsFalse(legacyResult.isValid);
    Assert::IsTrue(
        legacyResult.summary.find(L"amplitude-lift defaults were invalid") !=
        std::wstring::npos);
}

TEST_METHOD(LegacyBundleRequiresVaeFilesButWaveformIdentityDoesNot)
{
    TemporaryDirectory temp(L"architecture_specific_identity");

    auto const legacyBundle = temp.Path() / L"Legacy";
    EnsureValidModelBundle(legacyBundle);
    fs::remove(legacyBundle / L"vae" / L"ear_vae_v2_48k.pyt");
    auto const legacyResult = ValidateModelBundle(legacyBundle);
    Assert::IsFalse(legacyResult.isValid);
    Assert::AreEqual(L"Incomplete", legacyResult.status.c_str());
    Assert::IsTrue(
        legacyResult.summary.find(L"vae/ear_vae_v2_48k.pyt") !=
        std::wstring::npos);

    auto const waveformBundle = temp.Path() / L"Waveform";
    EnsureWaveformBundle(waveformBundle);
    auto const identityWithoutVae = CaptureModelBundleIdentity(waveformBundle);

    EnsureFile(waveformBundle / L"vae" / L"ear_vae_v2.json", "unused");
    EnsureFile(waveformBundle / L"vae" / L"ear_vae_v2_48k.pyt", "unused");
    auto const identityWithVae = CaptureModelBundleIdentity(waveformBundle);
    Assert::IsTrue(ModelBundleIdentityMatches(identityWithoutVae, identityWithVae));

    auto const payload = ParseIdentityPayload(identityWithVae);
    Assert::AreEqual(2, payload.at("required_file_count").get<int>());
    Assert::IsTrue(payload.at("architecture").get<std::string>() == "waveform");
}

TEST_METHOD(CaptureModelBundleIdentityClassifiesLocalBundlesAsUnverifiedSnapshots)
{
    TemporaryDirectory temp(L"model_bundle_identity");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto const identity = CaptureModelBundleIdentity(bundleRoot);
    auto const payload = ParseIdentityPayload(identity);

    Assert::AreEqual(
        std::wstring(kLocalUnverifiedSnapshotModelIdentityKind).c_str(),
        identity.provenanceKind.c_str());
    Assert::AreEqual(
        bundleRoot.lexically_normal().native().c_str(),
        identity.canonicalBundlePath.c_str());
    Assert::IsTrue(payload.at("model_class").get<std::string>() == "local_unverified");
    Assert::IsTrue(payload.at("architecture").get<std::string>() == "legacy_vae");
    Assert::AreEqual(4, payload.at("required_file_count").get<int>());
    Assert::IsTrue(
        payload.at("canonical_bundle_path").get<std::string>() ==
        winrt::to_string(winrt::hstring(bundleRoot.lexically_normal().native())));
    Assert::IsTrue(payload.contains("required_file_max_mtime_ms"));
    Assert::IsTrue(payload.contains("required_file_total_bytes"));
}
}
;
} // namespace Stereo2Spatial::Tests
