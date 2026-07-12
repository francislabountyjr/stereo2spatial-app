#include <CppUnitTest.h>

#include "Backend/Model/Stereo2SpatialPipelineContract.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(Stereo2SpatialPipelineContractTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(CanonicalizePipelineSolverNormalizesExpectedAliases)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(CanonicalizePipelineSolverRejectsUnsupportedValues)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(CanonicalizeSamplingOrderDefaultsAndNormalizesAliases)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResolveChunkFramesClampsOverlapAndShortInputs)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveRequestedChunkFramesClampsAndRejectsInvalidWindows)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(FixedWindowSpecsKeepTrainingContextAndPadOnlyTheTail)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(CanonicalizePipelineSolverNormalizesExpectedAliases){
                                                                                    Assert::AreEqual("heun", s2s::model::CanonicalizePipelineSolver("").c_str());
Assert::AreEqual("heun", s2s::model::CanonicalizePipelineSolver("AUTO").c_str());
Assert::AreEqual("unipc", s2s::model::CanonicalizePipelineSolver("UnIpC").c_str());
Assert::AreEqual("euler", s2s::model::CanonicalizePipelineSolver("EULER").c_str());
Assert::AreEqual("midpoint_rk2", s2s::model::CanonicalizePipelineSolver("midpoint-rk2").c_str());
Assert::AreEqual("res6s", s2s::model::CanonicalizePipelineSolver("res_6s").c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(CanonicalizePipelineSolverRejectsUnsupportedValues)
{
    Assert::ExpectException<std::runtime_error>([]()
                                                {
                auto const solver = s2s::model::CanonicalizePipelineSolver("ddim");
                (void)solver; });
}

TEST_METHOD(CanonicalizeSamplingOrderDefaultsAndNormalizesAliases)
{
    Assert::AreEqual(
        "timestep_major",
        s2s::model::CanonicalizePipelineSamplingOrder("").c_str());
    Assert::AreEqual(
        "timestep_major",
        s2s::model::CanonicalizePipelineSamplingOrder("Timestep-Major").c_str());
    Assert::AreEqual(
        "window_major",
        s2s::model::CanonicalizePipelineSamplingOrder("window_major").c_str());
    Assert::ExpectException<std::runtime_error>([]()
                                                {
        auto const order = s2s::model::CanonicalizePipelineSamplingOrder("song_major");
        (void)order; });
}

TEST_METHOD(ResolveChunkFramesClampsOverlapAndShortInputs)
{
    auto [chunkFrames, overlapFrames] =
        s2s::model::ResolveChunkFrames(80, 50.0, 4.0, 10.0);
    Assert::AreEqual(static_cast<int64_t>(80), chunkFrames);
    Assert::AreEqual(static_cast<int64_t>(0), overlapFrames);

    std::tie(chunkFrames, overlapFrames) =
        s2s::model::ResolveChunkFrames(500, 50.0, 4.0, 10.0);
    Assert::AreEqual(static_cast<int64_t>(200), chunkFrames);
    Assert::AreEqual(static_cast<int64_t>(199), overlapFrames);
}

TEST_METHOD(ResolveRequestedChunkFramesClampsAndRejectsInvalidWindows)
{
    auto const [chunkFrames, overlapFrames] =
        s2s::model::ResolveRequestedChunkFrames(120, 200, 250);
    Assert::AreEqual(static_cast<int64_t>(120), chunkFrames);
    Assert::AreEqual(static_cast<int64_t>(0), overlapFrames);

    auto const [defaultChunkFrames, defaultOverlapFrames] =
        s2s::model::ResolveRequestedChunkFrames(120, 0, 250);
    Assert::AreEqual(static_cast<int64_t>(120), defaultChunkFrames);
    Assert::AreEqual(static_cast<int64_t>(119), defaultOverlapFrames);

    Assert::ExpectException<std::runtime_error>([]()
                                                {
                auto const resolved = s2s::model::ResolveRequestedChunkFrames(0, 0, 0);
                (void)resolved; });
}

TEST_METHOD(FixedWindowSpecsKeepTrainingContextAndPadOnlyTheTail)
{
    auto const shortSpecs = s2s::model::BuildFixedInferenceWindowSpecs(80, 200, 40);
    Assert::AreEqual(static_cast<size_t>(1), shortSpecs.size());
    Assert::AreEqual(static_cast<int64_t>(0), shortSpecs[0].startFrame);
    Assert::AreEqual(static_cast<int64_t>(80), shortSpecs[0].validFrames);
    Assert::AreEqual(static_cast<int64_t>(120), shortSpecs[0].PaddedFrames());

    auto const longSpecs = s2s::model::BuildFixedInferenceWindowSpecs(450, 200, 40);
    Assert::AreEqual(static_cast<size_t>(3), longSpecs.size());
    Assert::AreEqual(static_cast<int64_t>(0), longSpecs[0].startFrame);
    Assert::AreEqual(static_cast<int64_t>(160), longSpecs[1].startFrame);
    Assert::AreEqual(static_cast<int64_t>(320), longSpecs[2].startFrame);
    Assert::AreEqual(static_cast<int64_t>(130), longSpecs[2].validFrames);
    Assert::AreEqual(static_cast<int64_t>(70), longSpecs[2].PaddedFrames());
    Assert::AreEqual(static_cast<int64_t>(450), longSpecs[2].EndFrame());
}
}
;
}
