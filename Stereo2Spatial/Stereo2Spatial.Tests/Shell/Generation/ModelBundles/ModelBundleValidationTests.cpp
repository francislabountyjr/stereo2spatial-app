#include "TestSupport.h"

#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <CppUnitTest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

#include <winrt/base.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

constexpr std::string_view kInvalidSpatialConfig = R"({
  "model_type": "spatial_dit",
  "architectures": ["SpatialDiT"]
})";
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ModelBundleValidationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ValidateModelBundleClassifiesReadyIncompleteAndInvalidBundles)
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

Stereo2Spatial::Tests::EnsureValidModelBundle(readyBundle);

Stereo2Spatial::Tests::EnsureValidModelBundle(incompleteBundle);
std::filesystem::remove(incompleteBundle / L"model.safetensors");

Stereo2Spatial::Tests::EnsureValidModelBundle(invalidBundle);
Stereo2Spatial::Tests::EnsureFile(invalidBundle / L"config.json", kInvalidSpatialConfig);

auto const readyResult = Stereo2Spatial::ValidateModelBundle(readyBundle);
Assert::IsTrue(readyResult.isValid);
Assert::AreEqual(L"Validated", readyResult.status.c_str());
Assert::AreEqual(
    L"Validated bundle structure; runtime load verifies compatibility.",
    readyResult.summary.c_str());

auto const incompleteResult = Stereo2Spatial::ValidateModelBundle(incompleteBundle);
Assert::IsFalse(incompleteResult.isValid);
Assert::AreEqual(L"Incomplete", incompleteResult.status.c_str());
Assert::IsTrue(
    incompleteResult.summary.find(L"Missing required bundle file: model.safetensors") != std::wstring::npos,
    L"Incomplete bundle summary did not explain the missing file.");

auto const invalidResult = Stereo2Spatial::ValidateModelBundle(invalidBundle);
Assert::IsFalse(invalidResult.isValid);
Assert::AreEqual(L"Invalid", invalidResult.status.c_str());
Assert::IsTrue(
    invalidResult.summary.find(L"Bundle config is missing required key '") != std::wstring::npos,
    L"Invalid bundle summary did not explain the malformed config.");
} // namespace Stereo2Spatial::Tests

TEST_METHOD(CaptureModelBundleIdentityClassifiesLocalBundlesAsUnverifiedSnapshots)
{
    TemporaryDirectory temp(L"model_bundle_identity");
    auto const bundleRoot = temp.Path() / L"Bundle";
    Stereo2Spatial::Tests::EnsureValidModelBundle(bundleRoot);

    auto const identity = Stereo2Spatial::CaptureModelBundleIdentity(bundleRoot);
    auto const payload = nlohmann::json::parse(
        winrt::to_string(winrt::hstring(identity.provenanceValue)));

    Assert::AreEqual(
        std::wstring(Stereo2Spatial::kLocalUnverifiedSnapshotModelIdentityKind).c_str(),
        identity.provenanceKind.c_str());
    Assert::AreEqual(
        bundleRoot.lexically_normal().native().c_str(),
        identity.canonicalBundlePath.c_str());
    Assert::IsTrue(payload.at("model_class").get<std::string>() == "local_unverified");
    Assert::IsTrue(
        payload.at("canonical_bundle_path").get<std::string>() ==
        winrt::to_string(winrt::hstring(bundleRoot.lexically_normal().native())));
    Assert::IsTrue(payload.contains("required_file_max_mtime_ms"));
    Assert::IsTrue(payload.contains("required_file_total_bytes"));
}
}
;
}
