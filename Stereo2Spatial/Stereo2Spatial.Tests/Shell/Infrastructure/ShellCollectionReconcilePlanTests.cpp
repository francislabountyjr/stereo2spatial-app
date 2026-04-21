#include "Shell/Infrastructure/ShellCollectionReconcilePlan.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellCollectionReconcilePlanTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildReconcilePlanKeepsMovesInsertsAndTrims)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildReconcilePlanHandlesPureInsertExpansion)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(BuildReconcilePlanKeepsMovesInsertsAndTrims){
                                    auto const plan = BuildShellCollectionReconcilePlan<std::wstring>(
                                        {L"alpha", L"beta", L"gamma"},
                                        {L"alpha", L"gamma", L"delta"});

Assert::AreEqual(3, static_cast<int>(plan.steps.size()));
Assert::AreEqual(
    static_cast<int>(ShellCollectionReconcileStepKind::Keep),
    static_cast<int>(plan.steps[0].kind));
Assert::AreEqual(
    static_cast<int>(ShellCollectionReconcileStepKind::MoveExisting),
    static_cast<int>(plan.steps[1].kind));
Assert::AreEqual(2, static_cast<int>(plan.steps[1].sourceIndex));
Assert::AreEqual(
    static_cast<int>(ShellCollectionReconcileStepKind::InsertNew),
    static_cast<int>(plan.steps[2].kind));
Assert::AreEqual(1, static_cast<int>(plan.trailingRemoveCount));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildReconcilePlanHandlesPureInsertExpansion)
{
    auto const plan = BuildShellCollectionReconcilePlan<int64_t>(
        {1, 3},
        {1, 2, 3});

    Assert::AreEqual(3, static_cast<int>(plan.steps.size()));
    Assert::AreEqual(
        static_cast<int>(ShellCollectionReconcileStepKind::Keep),
        static_cast<int>(plan.steps[0].kind));
    Assert::AreEqual(
        static_cast<int>(ShellCollectionReconcileStepKind::InsertNew),
        static_cast<int>(plan.steps[1].kind));
    Assert::AreEqual(
        static_cast<int>(ShellCollectionReconcileStepKind::Keep),
        static_cast<int>(plan.steps[2].kind));
    Assert::AreEqual(0, static_cast<int>(plan.trailingRemoveCount));
}
}
;
}
