#include "Shell/Catalog/CatalogViewport.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellCatalogViewportTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveLibraryTrackVisibleCountKeepsPinnedTracksVisible)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildPageLoadPlanDifferentiatesSearchAndBrowse)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(HistoryVisibilityAndContinuationPolicyStayConsistent)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ResolveLibraryTrackVisibleCountKeepsPinnedTracksVisible){
                                                std::vector<LibraryTrackSnapshot> tracks;
for (int64_t trackId = 1; trackId <= 5; ++trackId)
{
    tracks.push_back(LibraryTrackSnapshot{.trackId = trackId});
}

auto const visibleCount = ShellCatalogViewport::ResolveLibraryTrackVisibleCount(
    tracks,
    2,
    2,
    5,
    4,
    std::vector<int64_t>{3, 5});

Assert::AreEqual(static_cast<uint32_t>(5), visibleCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildPageLoadPlanDifferentiatesSearchAndBrowse)
{
    auto const browsePlan = ShellCatalogViewport::BuildPageLoadPlan(
        false,
        300,
        120,
        180,
        80);
    Assert::IsTrue(browsePlan.shouldLoad);
    Assert::AreEqual(static_cast<uint32_t>(180), browsePlan.targetCount);

    auto const searchPlan = ShellCatalogViewport::BuildPageLoadPlan(
        true,
        300,
        120,
        260,
        80);
    Assert::IsTrue(searchPlan.shouldLoad);
    Assert::AreEqual(static_cast<uint32_t>(200), searchPlan.targetCount);

    auto const saturatedPlan = ShellCatalogViewport::BuildPageLoadPlan(
        true,
        200,
        200,
        260,
        80);
    Assert::IsFalse(saturatedPlan.shouldLoad);
    Assert::AreEqual(static_cast<uint32_t>(0), saturatedPlan.targetCount);
}

TEST_METHOD(HistoryVisibilityAndContinuationPolicyStayConsistent)
{
    auto const visibleCount = ShellCatalogViewport::ResolveHistoryJobVisibleCount(
        90,
        0,
        120);
    Assert::AreEqual(static_cast<uint32_t>(90), visibleCount);

    Assert::AreEqual(
        static_cast<uint32_t>(120),
        ShellCatalogViewport::ResolveNextIncrementalVisibleCount(0, 120, 120));
    Assert::AreEqual(
        static_cast<uint32_t>(240),
        ShellCatalogViewport::ResolveNextIncrementalVisibleCount(120, 120, 120));

    Assert::IsFalse(
        ShellCatalogViewport::ShouldLoadMore(true, 90, 90, true));
    Assert::IsTrue(
        ShellCatalogViewport::ShouldLoadMore(false, 90, 90, true));

    Assert::IsTrue(
        ShellCatalogViewport::NeedsProjectedContinuation(true, 180, 150, 200));
    Assert::IsFalse(
        ShellCatalogViewport::NeedsProjectedContinuation(false, 120, 120, 120));
}
}
;
}
