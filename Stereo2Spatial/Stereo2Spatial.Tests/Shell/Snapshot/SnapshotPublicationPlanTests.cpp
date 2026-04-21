#include "Shell/Snapshot/SnapshotPublicationPlan.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotPublicationPlanTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildPublicationPlanDifferentiatesFullSnapshotPublishes)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildPublicationPlanCapturesTargetedProjectionRefreshes)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(BuildPublicationPlanDifferentiatesFullSnapshotPublishes){
                                    auto const stablePlan = BuildShellSnapshotPublicationPlan(
                                        ShellSnapshotPublicationKind::FullStable);
Assert::IsTrue(stablePlan.restoreSelections);
Assert::IsTrue(stablePlan.raiseSnapshotPropertyChanges);
Assert::IsFalse(stablePlan.raiseProjectionPropertyChanges);

auto const projectionPlan = BuildShellSnapshotPublicationPlan(
    ShellSnapshotPublicationKind::FullProjection);
Assert::IsTrue(projectionPlan.restoreSelections);
Assert::IsFalse(projectionPlan.raiseSnapshotPropertyChanges);
Assert::IsTrue(projectionPlan.raiseProjectionPropertyChanges);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildPublicationPlanCapturesTargetedProjectionRefreshes)
{
    auto const tracksPlan = BuildShellSnapshotPublicationPlan(
        ShellSnapshotPublicationKind::ProjectedLibraryTracks);
    Assert::IsTrue(tracksPlan.restoreSelections);
    Assert::IsTrue(tracksPlan.raiseLibraryTrackCollectionProperty);
    Assert::IsTrue(tracksPlan.raiseLibraryTrackStateProperties);
    Assert::IsTrue(tracksPlan.raiseLibraryPropertyChanges);
    Assert::IsTrue(tracksPlan.scheduleLibraryTrackContinuation);

    auto const queuePlan = BuildShellSnapshotPublicationPlan(
        ShellSnapshotPublicationKind::ProjectedLibraryQueue);
    Assert::IsTrue(queuePlan.raiseLibraryQueueCollectionProperty);
    Assert::IsTrue(queuePlan.raiseLibraryQueueStateProperties);
    Assert::IsFalse(queuePlan.restoreSelections);

    auto const historyPlan = BuildShellSnapshotPublicationPlan(
        ShellSnapshotPublicationKind::ProjectedHistoryJobs);
    Assert::IsTrue(historyPlan.raiseHistoryCollectionProperty);
    Assert::IsTrue(historyPlan.raiseHistoryStateProperties);
    Assert::IsTrue(historyPlan.scheduleHistoryContinuation);
}
}
;
}
