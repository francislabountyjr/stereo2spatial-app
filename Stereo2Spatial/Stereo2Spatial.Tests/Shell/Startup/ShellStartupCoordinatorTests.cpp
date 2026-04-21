#include "Shell/Startup/ShellStartupCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellStartupCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(StartupTransitionsOnlyFireOnce)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildCheckpointDetailsPrefixesElapsedMilliseconds)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(StartupTransitionsOnlyFireOnce){
                                    ShellStartupCoordinator coordinator;

Assert::IsTrue(coordinator.ScheduleDeferredStartup());
Assert::IsFalse(coordinator.ScheduleDeferredStartup());

Assert::IsTrue(coordinator.TriggerQueuePump());
Assert::IsFalse(coordinator.TriggerQueuePump());

Assert::IsTrue(coordinator.TakeWindowHandleInitializationLog());
Assert::IsFalse(coordinator.TakeWindowHandleInitializationLog());

Assert::IsTrue(coordinator.TakeInitialSnapshotRefreshLog());
Assert::IsFalse(coordinator.TakeInitialSnapshotRefreshLog());

Assert::IsTrue(coordinator.TakeInitialSnapshotPublishedLog());
Assert::IsFalse(coordinator.TakeInitialSnapshotPublishedLog());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildCheckpointDetailsPrefixesElapsedMilliseconds)
{
    auto const start = ShellStartupCoordinator::Clock::time_point{};
    ShellStartupCoordinator coordinator{start};

    auto details = coordinator.BuildCheckpointDetails(
        L"section=library",
        start + std::chrono::milliseconds{125});
    Assert::AreEqual(L"elapsed_ms=125; section=library", details.c_str());

    details = coordinator.BuildCheckpointDetails(
        {},
        start + std::chrono::milliseconds{42});
    Assert::AreEqual(L"elapsed_ms=42", details.c_str());
}
}
;
}
