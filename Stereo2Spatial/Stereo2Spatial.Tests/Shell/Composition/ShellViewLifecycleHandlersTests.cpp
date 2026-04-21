#include "Shell/Composition/ShellViewLifecycleHandlers.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ShellViewLifecycleHarness
{
    int unregisterDeferredStartupLoadedHandlerCount = 0;
    int stopActionSummaryTimerCount = 0;
    int stopRefreshTimerCount = 0;
    int stopProgressFlushTimerCount = 0;
    int stopPlaybackSeekTimerCount = 0;
    int releaseViewportInteractionsCount = 0;
    int releaseSystemMediaTransportBridgeCount = 0;
    int scheduleDeferredStartupCount = 0;

    [[nodiscard]] ::Stereo2Spatial::ShellViewLifecycleTeardownContext BuildTeardownContext()
    {
        return ::Stereo2Spatial::ShellViewLifecycleTeardownContext{
            .unregisterDeferredStartupLoadedHandler =
                [this]()
            {
                ++unregisterDeferredStartupLoadedHandlerCount;
            },
            .stopActionSummaryTimer =
                [this]()
            {
                ++stopActionSummaryTimerCount;
            },
            .stopRefreshTimer =
                [this]()
            {
                ++stopRefreshTimerCount;
            },
            .stopProgressFlushTimer =
                [this]()
            {
                ++stopProgressFlushTimerCount;
            },
            .stopPlaybackSeekTimer =
                [this]()
            {
                ++stopPlaybackSeekTimerCount;
            },
            .releaseViewportInteractions =
                [this]()
            {
                ++releaseViewportInteractionsCount;
            },
            .releaseSystemMediaTransportBridge =
                [this]()
            {
                ++releaseSystemMediaTransportBridgeCount;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellViewLifecycleHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(DeferredStartupLoadedInteractionUnregistersHandlerAndSchedulesOnce)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ShellViewLifecycleTeardownStopsAndReleasesResourcesOnce)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(DeferredStartupLoadedInteractionUnregistersHandlerAndSchedulesOnce){
                                    ShellViewLifecycleHarness harness;
::Stereo2Spatial::ShellViewLifecycleInteractionState state;
::Stereo2Spatial::MarkDeferredStartupLoadedHandlerRegistered(state);

auto const unregisterLoadedHandler =
    [&harness]()
{
    ++harness.unregisterDeferredStartupLoadedHandlerCount;
};
auto const scheduleDeferredStartup =
    [&harness]()
{
    ++harness.scheduleDeferredStartupCount;
};

::Stereo2Spatial::ExecuteDeferredStartupLoadedInteraction(
    state,
    unregisterLoadedHandler,
    scheduleDeferredStartup);
::Stereo2Spatial::ExecuteDeferredStartupLoadedInteraction(
    state,
    unregisterLoadedHandler,
    scheduleDeferredStartup);

Assert::AreEqual(1, harness.unregisterDeferredStartupLoadedHandlerCount);
Assert::AreEqual(1, harness.scheduleDeferredStartupCount);
Assert::IsFalse(state.deferredStartupLoadedHandlerRegistered);
Assert::IsTrue(state.deferredStartupLoadedHandled);
Assert::IsFalse(state.teardownCompleted);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ShellViewLifecycleTeardownStopsAndReleasesResourcesOnce)
{
    ShellViewLifecycleHarness harness;
    ::Stereo2Spatial::ShellViewLifecycleInteractionState state;
    ::Stereo2Spatial::MarkDeferredStartupLoadedHandlerRegistered(state);

    auto const teardownContext = harness.BuildTeardownContext();

    ::Stereo2Spatial::ExecuteShellViewLifecycleTeardown(
        state,
        teardownContext);
    ::Stereo2Spatial::ExecuteShellViewLifecycleTeardown(
        state,
        teardownContext);
    ::Stereo2Spatial::ExecuteDeferredStartupLoadedInteraction(
        state,
        [&harness]()
        {
            ++harness.unregisterDeferredStartupLoadedHandlerCount;
        },
        [&harness]()
        {
            ++harness.scheduleDeferredStartupCount;
        });

    Assert::AreEqual(1, harness.unregisterDeferredStartupLoadedHandlerCount);
    Assert::AreEqual(1, harness.stopActionSummaryTimerCount);
    Assert::AreEqual(1, harness.stopRefreshTimerCount);
    Assert::AreEqual(1, harness.stopProgressFlushTimerCount);
    Assert::AreEqual(1, harness.stopPlaybackSeekTimerCount);
    Assert::AreEqual(1, harness.releaseViewportInteractionsCount);
    Assert::AreEqual(1, harness.releaseSystemMediaTransportBridgeCount);
    Assert::AreEqual(0, harness.scheduleDeferredStartupCount);
    Assert::IsFalse(state.deferredStartupLoadedHandlerRegistered);
    Assert::IsTrue(state.teardownCompleted);
}
}
;
}
