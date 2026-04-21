#include "Shell/Refresh/RefreshCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellRefreshCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ProjectionWithoutSnapshotPromotesToReload)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ProjectionQueuedDuringReloadRunsAfterReloadCompletes)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ReloadDominatesPendingProjection)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(StaleProjectionResultQueuesAnotherProjectionPass)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(ProjectionWithoutSnapshotPromotesToReload){
                                                            ShellRefreshCoordinator coordinator;

coordinator.QueueProjection(false);

Assert::IsTrue(coordinator.HasPendingReload());
Assert::IsFalse(coordinator.HasPendingProjection());

auto const operation = coordinator.BeginNext(false);
Assert::IsTrue(operation.HasWork());
Assert::AreEqual(
    static_cast<int>(ShellRefreshOperationKind::Reload),
    static_cast<int>(operation.kind));
Assert::IsTrue(coordinator.IsInFlight());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ProjectionQueuedDuringReloadRunsAfterReloadCompletes)
{
    ShellRefreshCoordinator coordinator;

    coordinator.QueueReload();
    auto const firstOperation = coordinator.BeginNext(false);
    Assert::AreEqual(
        static_cast<int>(ShellRefreshOperationKind::Reload),
        static_cast<int>(firstOperation.kind));

    coordinator.QueueProjection(false);
    Assert::IsTrue(coordinator.HasPendingProjection());

    coordinator.CompleteReload();
    auto const secondOperation = coordinator.BeginNext(true);
    Assert::AreEqual(
        static_cast<int>(ShellRefreshOperationKind::Reproject),
        static_cast<int>(secondOperation.kind));
    Assert::IsTrue(coordinator.IsInFlight());
}

TEST_METHOD(ReloadDominatesPendingProjection)
{
    ShellRefreshCoordinator coordinator;

    coordinator.QueueProjection(true);
    coordinator.QueueReload();

    Assert::IsTrue(coordinator.HasPendingProjection());
    Assert::IsTrue(coordinator.HasPendingReload());

    auto const operation = coordinator.BeginNext(true);
    Assert::AreEqual(
        static_cast<int>(ShellRefreshOperationKind::Reload),
        static_cast<int>(operation.kind));
    Assert::IsFalse(coordinator.HasPendingProjection());
    Assert::IsFalse(coordinator.HasPendingReload());
}

TEST_METHOD(StaleProjectionResultQueuesAnotherProjectionPass)
{
    ShellRefreshCoordinator coordinator;

    coordinator.QueueProjection(true);
    auto const firstOperation = coordinator.BeginNext(true);
    Assert::AreEqual(
        static_cast<int>(ShellRefreshOperationKind::Reproject),
        static_cast<int>(firstOperation.kind));

    coordinator.CompleteProjection(true);

    Assert::IsFalse(coordinator.IsInFlight());
    Assert::IsTrue(coordinator.HasPendingProjection());

    auto const secondOperation = coordinator.BeginNext(true);
    Assert::AreEqual(
        static_cast<int>(ShellRefreshOperationKind::Reproject),
        static_cast<int>(secondOperation.kind));
}
}
;
}
