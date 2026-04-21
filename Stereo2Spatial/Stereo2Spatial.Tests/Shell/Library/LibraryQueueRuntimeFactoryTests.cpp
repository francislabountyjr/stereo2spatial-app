#include "Shell/Library/LibraryQueueRuntimeFactory.h"

#include <CppUnitTest.h>

#include <memory>
#include <mutex>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryQueueRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellLibraryQueueRuntimeStartsJobsAndQueuesProgressWithoutShellView)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellLibraryQueueRuntimeSelectsConfiguredPreparedGenerationExecutor)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellLibraryQueueRuntimeHonorsNotificationSetting)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(BuildShellLibraryQueueRuntimeStartsJobsAndQueuesProgressWithoutShellView){
                                                auto const progressState =
                                                    std::make_shared<::Stereo2Spatial::ShellProgressInteractionState>();
::Stereo2Spatial::ShellProgressInteractionContext progressContext;
int flushArmCount = 0;
progressContext.armProgressFlushTimer =
    [&flushArmCount]()
{
    ++flushArmCount;
};

int64_t startedQueueJobId = 0;
std::wstring startedSummary;
std::wstring startedStatus;
bool startedCanCancel = false;

auto const runtime = ::Stereo2Spatial::BuildShellLibraryQueueRuntime(
    {
        .progressState = progressState,
        .progressContext = progressContext,
        .setLibraryQueueItemState =
            [&](int64_t const queueJobId,
                std::wstring_view const summary,
                std::wstring_view const status,
                bool,
                bool const canCancel,
                bool,
                bool)
        {
            startedQueueJobId = queueJobId;
            startedSummary = summary;
            startedStatus = status;
            startedCanCancel = canCancel;
        },
    });

runtime.startedQueueJob(42);
runtime.reportQueueJobProgress(42, L"Running native generation.");

Assert::AreEqual(static_cast<int64_t>(42), startedQueueJobId);
Assert::AreEqual(L"Starting generation.", startedSummary.c_str());
Assert::AreEqual(L"Running", startedStatus.c_str());
Assert::IsTrue(startedCanCancel);
Assert::AreEqual(1, flushArmCount);

{
    std::lock_guard const guard(progressState->mutex);
    Assert::IsTrue(progressState->flushArmed);
    auto const pending = progressState->pendingQueueSummaries.find(42);
    Assert::IsTrue(pending != progressState->pendingQueueSummaries.end());
    Assert::AreEqual(L"Running native generation.", pending->second.c_str());
}

runtime.clearQueueJobProgress(42);

{
    std::lock_guard const guard(progressState->mutex);
    Assert::IsTrue(progressState->pendingQueueSummaries.empty());
}
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellLibraryQueueRuntimeSelectsConfiguredPreparedGenerationExecutor)
{
    auto const liveRuntime = ::Stereo2Spatial::BuildShellLibraryQueueRuntime(
        {
            .livePreparedGenerationExecutorFactory =
                []()
            {
                return ::Stereo2Spatial::PreparedGenerationExecutor(
                    [](auto const&, auto const&, auto const&)
                    {
                        ::Stereo2Spatial::GenerationJobExecutionUpdate update;
                        update.statusDetail = L"live";
                        return update;
                    });
            },
            .simulatedPreparedGenerationExecutorFactory =
                []()
            {
                return ::Stereo2Spatial::PreparedGenerationExecutor(
                    [](auto const&, auto const&, auto const&)
                    {
                        ::Stereo2Spatial::GenerationJobExecutionUpdate update;
                        update.statusDetail = L"simulated";
                        return update;
                    });
            },
        });

    auto const simulatedRuntime = ::Stereo2Spatial::BuildShellLibraryQueueRuntime(
        {
            .simulateGenerationForAutomation = true,
            .livePreparedGenerationExecutorFactory =
                []()
            {
                return ::Stereo2Spatial::PreparedGenerationExecutor(
                    [](auto const&, auto const&, auto const&)
                    {
                        ::Stereo2Spatial::GenerationJobExecutionUpdate update;
                        update.statusDetail = L"live";
                        return update;
                    });
            },
            .simulatedPreparedGenerationExecutorFactory =
                []()
            {
                return ::Stereo2Spatial::PreparedGenerationExecutor(
                    [](auto const&, auto const&, auto const&)
                    {
                        ::Stereo2Spatial::GenerationJobExecutionUpdate update;
                        update.statusDetail = L"simulated";
                        return update;
                    });
            },
        });

    auto const liveExecutor = liveRuntime.makePreparedGenerationExecutor();
    auto const simulatedExecutor = simulatedRuntime.makePreparedGenerationExecutor();

    Assert::AreEqual(
        L"live",
        liveExecutor({}, {}, {}).statusDetail.c_str());
    Assert::AreEqual(
        L"simulated",
        simulatedExecutor({}, {}, {}).statusDetail.c_str());
}

TEST_METHOD(BuildShellLibraryQueueRuntimeHonorsNotificationSetting)
{
    bool lastNotificationsEnabled = false;
    int lastProcessedCount = 0;
    int lastCompletedCount = 0;
    int lastFailedCount = 0;

    auto const runtime = ::Stereo2Spatial::BuildShellLibraryQueueRuntime(
        {
            .queueCompletionNotificationsEnabled =
                []()
            {
                return true;
            },
            .executeQueueFinishedNotification =
                [&](bool const notificationsEnabled,
                    int const processedCount,
                    int const completedCount,
                    int const failedCount)
            {
                lastNotificationsEnabled = notificationsEnabled;
                lastProcessedCount = processedCount;
                lastCompletedCount = completedCount;
                lastFailedCount = failedCount;
            },
        });

    runtime.executeQueueFinishedNotification(5, 4, 1);

    Assert::IsTrue(lastNotificationsEnabled);
    Assert::AreEqual(5, lastProcessedCount);
    Assert::AreEqual(4, lastCompletedCount);
    Assert::AreEqual(1, lastFailedCount);
}
}
;
}
