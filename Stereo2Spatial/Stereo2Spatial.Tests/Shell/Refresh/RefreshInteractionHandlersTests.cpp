#include "Shell/Refresh/RefreshInteractionHandlers.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct RefreshInteractionHarness
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    std::wstring actionSummary;
    int timerRestartCount = 0;
    int queuedScheduleCount = 0;
    int reloadStartCount = 0;
    int projectionStartCount = 0;
    bool hasLoadedSnapshot = false;
    bool timerAvailable = false;

    [[nodiscard]] ::Stereo2Spatial::ShellRefreshInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellRefreshInteractionContext{
            .buildRefreshSchedulerContext =
                [this]()
            {
                return ::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext{
                    .refreshCoordinator = coordinator,
                    .hasLoadedSnapshot =
                        [this]()
                    {
                        return hasLoadedSnapshot;
                    },
                    .scheduleQueuedRefresh =
                        [this]()
                    {
                        ++queuedScheduleCount;
                    },
                    .refreshSnapshotAsync =
                        [this]()
                    {
                        ++reloadStartCount;
                    },
                    .reprojectSnapshotAsync =
                        [this]()
                    {
                        ++projectionStartCount;
                    },
                };
            },
            .restartRefreshTimer =
                [this]()
            {
                ++timerRestartCount;
                return timerAvailable;
            },
            .updateActionSummary =
                [this](winrt::hstring const& summary)
            {
                actionSummary = summary.c_str();
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellRefreshInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteScheduleQueuedRefreshInteractionUsesTimerWhenAvailable)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteScheduleQueuedRefreshInteractionFallsBackToImmediateStart)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueRefreshInteractionPublishesSummaryAndQueuesReload)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueProjectionRefreshInteractionQueuesProjectionWithoutSummary)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(ExecuteScheduleQueuedRefreshInteractionUsesTimerWhenAvailable){
                                                            RefreshInteractionHarness harness;
harness.timerAvailable = true;
harness.coordinator.QueueReload();

::Stereo2Spatial::ExecuteScheduleQueuedRefreshInteraction(
    harness.BuildContext());

Assert::AreEqual(1, harness.timerRestartCount);
Assert::AreEqual(0, harness.reloadStartCount);
Assert::IsTrue(harness.coordinator.HasPendingReload());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteScheduleQueuedRefreshInteractionFallsBackToImmediateStart)
{
    RefreshInteractionHarness harness;
    harness.coordinator.QueueReload();

    ::Stereo2Spatial::ExecuteScheduleQueuedRefreshInteraction(
        harness.BuildContext());

    Assert::AreEqual(1, harness.timerRestartCount);
    Assert::AreEqual(1, harness.reloadStartCount);
    Assert::AreEqual(0, harness.projectionStartCount);
    Assert::IsTrue(harness.coordinator.IsInFlight());
}

TEST_METHOD(ExecuteQueueRefreshInteractionPublishesSummaryAndQueuesReload)
{
    RefreshInteractionHarness harness;

    ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
        harness.BuildContext(),
        winrt::hstring{L"Refreshing library..."});

    Assert::AreEqual(L"Refreshing library...", harness.actionSummary.c_str());
    Assert::AreEqual(1, harness.queuedScheduleCount);
    Assert::IsTrue(harness.coordinator.HasPendingReload());
}

TEST_METHOD(ExecuteQueueProjectionRefreshInteractionQueuesProjectionWithoutSummary)
{
    RefreshInteractionHarness harness;
    harness.hasLoadedSnapshot = true;

    ::Stereo2Spatial::ExecuteQueueProjectionRefreshInteraction(
        harness.BuildContext());

    Assert::AreEqual(L"", harness.actionSummary.c_str());
    Assert::AreEqual(1, harness.queuedScheduleCount);
    Assert::IsTrue(harness.coordinator.HasPendingProjection());
    Assert::IsFalse(harness.coordinator.HasPendingReload());
}
}
;
}
