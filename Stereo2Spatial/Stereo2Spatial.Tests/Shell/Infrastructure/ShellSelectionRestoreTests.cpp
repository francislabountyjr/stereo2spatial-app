#include "Shell/Infrastructure/ShellSelectionRestore.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSelectionRestoreTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildSelectionRestorePlanKeepsVisibleSelectionsAndAppendsPrimaryTrack)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildSelectionRestorePlanDropsMissingSelections)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(BuildSelectionRestorePlanKeepsVisibleSelectionsAndAppendsPrimaryTrack){
                                    auto const plan = BuildShellSelectionRestorePlan(
                                        std::vector<int64_t>{10, 20, 30},
                                        std::vector<int64_t>{30},
                                        20,
                                        std::vector<std::wstring>{L"model-a", L"model-b"},
                                        L"model-b",
                                        [](std::wstring_view left, std::wstring_view right)
                                        {
                                            return left == right;
                                        });

Assert::IsTrue(plan.hasPrimaryLibraryTrack);
Assert::AreEqual(static_cast<uint32_t>(1), plan.primaryLibraryTrackIndex);
Assert::AreEqual(2, static_cast<int>(plan.selectedLibraryTrackIndices.size()));
Assert::AreEqual(static_cast<uint32_t>(2), plan.selectedLibraryTrackIndices[0]);
Assert::AreEqual(static_cast<uint32_t>(1), plan.selectedLibraryTrackIndices[1]);
Assert::AreEqual(2, static_cast<int>(plan.selectedLibraryTrackIds.size()));
Assert::AreEqual(static_cast<int64_t>(30), plan.selectedLibraryTrackIds[0]);
Assert::AreEqual(static_cast<int64_t>(20), plan.selectedLibraryTrackIds[1]);
Assert::IsTrue(plan.hasSelectedModel);
Assert::AreEqual(static_cast<uint32_t>(1), plan.selectedModelIndex);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildSelectionRestorePlanDropsMissingSelections)
{
    auto const plan = BuildShellSelectionRestorePlan(
        std::vector<int64_t>{100, 200},
        std::vector<int64_t>{300, 400},
        400,
        std::vector<std::wstring>{L"visible-model"},
        L"missing-model",
        [](std::wstring_view left, std::wstring_view right)
        {
            return left == right;
        });

    Assert::IsFalse(plan.hasPrimaryLibraryTrack);
    Assert::AreEqual(0, static_cast<int>(plan.selectedLibraryTrackIndices.size()));
    Assert::AreEqual(0, static_cast<int>(plan.selectedLibraryTrackIds.size()));
    Assert::IsFalse(plan.hasSelectedModel);
}
}
;
}
