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
                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveChunkFramesClampsOverlapAndShortInputs)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResolveRequestedChunkFramesClampsAndRejectsInvalidWindows)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(CanonicalizePipelineSolverNormalizesExpectedAliases){
                                                            Assert::AreEqual("heun", s2s::model::CanonicalizePipelineSolver("").c_str());
Assert::AreEqual("heun", s2s::model::CanonicalizePipelineSolver("AUTO").c_str());
Assert::AreEqual("unipc", s2s::model::CanonicalizePipelineSolver("UnIpC").c_str());
Assert::AreEqual("euler", s2s::model::CanonicalizePipelineSolver("EULER").c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(CanonicalizePipelineSolverRejectsUnsupportedValues)
{
    Assert::ExpectException<std::runtime_error>([]()
                                                {
                auto const solver = s2s::model::CanonicalizePipelineSolver("ddim");
                (void)solver; });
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
}
;
}
