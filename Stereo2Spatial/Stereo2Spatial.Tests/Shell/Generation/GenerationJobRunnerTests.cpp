#include "TestSupport.h"

#include "Shell/Generation/GenerationJobRunner.h"

#include <CppUnitTest.h>

#include <filesystem>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

Stereo2Spatial::PreparedGenerationJob MakePreparedJob(fs::path const& root)
{
    Stereo2Spatial::PreparedGenerationJob job;
    job.sessionName = L"Runner Track";
    job.inputTitle = L"Runner Track";
    job.inputPath = (root / L"input.wav").wstring();
    job.modelTitle = L"Runner Model";
    job.modelPath = (root / L"model").wstring();
    job.hrtfTitle = L"Runner HRTF";
    job.hrtfPath = (root / L"hrtf").wstring();
    job.outputRoot = (root / L"output").wstring();
    job.preferredDevice = L"cuda";
    job.inferenceSolver = L"heun";
    job.inferenceSolverSteps = 64;
    job.samplingOrder = L"window_major";
    job.mixStyle = std::vector<float>{0.1F, 0.2F, 0.3F};
    job.mixStyleLabel = L"Custom";
    job.generationSeed = 424242;
    return job;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellGenerationJobRunnerTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildNativeGenerationRequestLeavesExistingSpatialPathEmptyWhenArtifactIsMissing)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildNativeGenerationRequestReusesExistingSpatialArtifactWhenPresent)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildNativeGenerationRequestMakesDirectBinauralIndependentOfSpatialAndHrtfArtifacts)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(BuildNativeGenerationRequestLeavesExistingSpatialPathEmptyWhenArtifactIsMissing){
                                                TemporaryDirectory temp(L"generation_job_runner_missing_spatial");
auto const root = temp.Path();
EnsureValidModelBundle(root / L"model");
fs::create_directories(root / L"hrtf");
fs::create_directories(root / L"output");
EnsureFile(root / L"input.wav");

auto const request = BuildNativeGenerationRequest(MakePreparedJob(root));

Assert::IsTrue(request.existingSpatialArtifactPath.empty());
Assert::IsFalse(request.regenerateSpatialArtifact);
Assert::IsTrue(request.writeBinauralArtifact);
Assert::IsTrue(request.samplingOrder == "window_major");
Assert::IsTrue(request.mixStyle.has_value());
Assert::IsTrue(*request.mixStyle == std::vector<float>({0.1F, 0.2F, 0.3F}));
Assert::IsTrue(request.mixStyleLabel == "Custom");
Assert::AreEqual(static_cast<int64_t>(424242), request.seed);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildNativeGenerationRequestReusesExistingSpatialArtifactWhenPresent)
{
    TemporaryDirectory temp(L"generation_job_runner_existing_spatial");
    auto const root = temp.Path();
    EnsureValidModelBundle(root / L"model");
    fs::create_directories(root / L"hrtf");
    fs::create_directories(root / L"output");
    EnsureFile(root / L"input.wav");
    auto const spatialArtifactPath = root / L"output" / L"spatial_714.wav";
    EnsureFile(spatialArtifactPath);

    auto job = MakePreparedJob(root);
    auto request = BuildNativeGenerationRequest(job);
    Assert::AreEqual(
        fs::weakly_canonical(spatialArtifactPath).native().c_str(),
        request.existingSpatialArtifactPath.native().c_str());
    Assert::AreEqual(static_cast<int64_t>(424242), request.seed);

    job.regenerateSpatialArtifact = true;
    auto const regeneratedRequest = BuildNativeGenerationRequest(job);
    Assert::IsTrue(regeneratedRequest.existingSpatialArtifactPath.empty());
    Assert::AreEqual(static_cast<int64_t>(424242), regeneratedRequest.seed);
}

TEST_METHOD(BuildNativeGenerationRequestMakesDirectBinauralIndependentOfSpatialAndHrtfArtifacts)
{
    TemporaryDirectory temp(L"generation_job_runner_direct_binaural");
    auto const root = temp.Path();
    EnsureValidWaveformModelBundle(root / L"model");
    fs::create_directories(root / L"hrtf");
    fs::create_directories(root / L"output");
    EnsureFile(root / L"input.wav");
    EnsureFile(root / L"output" / L"spatial_714.wav");

    auto job = MakePreparedJob(root);
    job.writeBinauralArtifact = false;
    job.deleteSpatialArtifactAfterBinaural = true;

    auto const request = BuildNativeGenerationRequest(job);
    Assert::IsTrue(request.existingSpatialArtifactPath.empty());
    Assert::IsTrue(request.hrtfAssetPath.empty());
    Assert::IsTrue(request.writeBinauralArtifact);
    Assert::IsFalse(request.deleteSpatialArtifactAfterBinaural);

    job.regenerateSpatialArtifact = true;
    auto const regeneratedRequest = BuildNativeGenerationRequest(job);
    Assert::IsTrue(regeneratedRequest.regenerateSpatialArtifact);
    Assert::IsTrue(regeneratedRequest.writeBinauralArtifact);
}
}
;
} // namespace Stereo2Spatial::Tests
