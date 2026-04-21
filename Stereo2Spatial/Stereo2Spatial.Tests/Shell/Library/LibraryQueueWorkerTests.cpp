#include "Shell/Library/LibraryQueueWorker.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryQueueWorkerTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildLibraryQueueWorkerTerminalSummaryReflectsWorkerOutcome)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteNextLibraryQueueWorkerStepReturnsQueueEmptyWhenNoJobsRemain)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteNextLibraryQueueWorkerStepReportsTakeNextFailures)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteNextLibraryQueueWorkerStepForwardsStartedAndProgressCallbacks)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(BuildLibraryQueueWorkerTerminalSummaryReflectsWorkerOutcome){
                                                            Assert::AreEqual(L"", BuildLibraryQueueWorkerTerminalSummary(0, 0).c_str());
Assert::AreEqual(L"Queue finished.", BuildLibraryQueueWorkerTerminalSummary(3, 0).c_str());
Assert::AreEqual(L"Queue finished with errors.", BuildLibraryQueueWorkerTerminalSummary(3, 1).c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteNextLibraryQueueWorkerStepReturnsQueueEmptyWhenNoJobsRemain)
{
    auto const result = ExecuteNextLibraryQueueWorkerStep(
        ShellLibraryQueueWorkerStepContext{
            .stateRootPath = LR"(C:\state)",
            .preferredDevice = "gpu",
            .visibleHistoryJobCount = 12,
            .takeNextQueuedJob =
                [](std::wstring_view)
            {
                return std::optional<QueuedLibraryGenerationJob>{};
            },
        });

    Assert::IsTrue(result.queueEmpty);
    Assert::IsFalse(result.queuedJob.has_value());
    Assert::AreEqual(L"", result.terminalSummary.c_str());
}

TEST_METHOD(ExecuteNextLibraryQueueWorkerStepReportsTakeNextFailures)
{
    auto const result = ExecuteNextLibraryQueueWorkerStep(
        ShellLibraryQueueWorkerStepContext{
            .stateRootPath = LR"(C:\state)",
            .preferredDevice = "gpu",
            .visibleHistoryJobCount = 12,
            .takeNextQueuedJob =
                [](std::wstring_view) -> std::optional<QueuedLibraryGenerationJob>
            {
                throw std::runtime_error("database busy");
            },
        });

    Assert::IsFalse(result.queueEmpty);
    Assert::IsFalse(result.queuedJob.has_value());
    Assert::AreEqual(
        L"Failed to start the next queued generation: database busy",
        result.terminalSummary.c_str());
}

TEST_METHOD(ExecuteNextLibraryQueueWorkerStepForwardsStartedAndProgressCallbacks)
{
    int startedQueueJobId = 0;
    int progressedQueueJobId = 0;
    std::wstring progressSummary;
    std::wstring receivedStateRoot;
    std::string receivedPreferredDevice;
    uint32_t receivedVisibleHistoryJobCount = 0;
    bool executorProvided = false;

    auto const result = ExecuteNextLibraryQueueWorkerStep(
        ShellLibraryQueueWorkerStepContext{
            .stateRootPath = LR"(C:\state)",
            .preferredDevice = "gpu",
            .visibleHistoryJobCount = 24,
            .preparedGenerationExecutor =
                [](PreparedGenerationJob const&, GenerationJobProgressCallback const&, GenerationJobCancellationCallback const&)
            {
                return GenerationJobExecutionUpdate{};
            },
            .takeNextQueuedJob =
                [](std::wstring_view)
            {
                QueuedLibraryGenerationJob job;
                job.queueJobId = 77;
                job.trackId = 19;
                job.title = L"Atlas";
                return std::optional<QueuedLibraryGenerationJob>{job};
            },
            .executeQueuedJob =
                [&](std::wstring_view const stateRootPath,
                    QueuedLibraryGenerationJob const& queuedJob,
                    std::string_view const preferredDevice,
                    uint32_t const visibleHistoryJobCount,
                    GenerationJobProgressCallback const& progressCallback,
                    PreparedGenerationExecutor const& preparedGenerationExecutor)
            {
                receivedStateRoot = std::wstring(stateRootPath);
                receivedPreferredDevice = std::string(preferredDevice);
                receivedVisibleHistoryJobCount = visibleHistoryJobCount;
                executorProvided = static_cast<bool>(preparedGenerationExecutor);
                progressCallback(L"Rendering...");

                QueuedLibraryGenerationExecutionResult executionResult;
                executionResult.completed = true;
                executionResult.terminalSummary =
                    L"Completed queued generation for '" + queuedJob.title + L"'.";
                return executionResult;
            },
            .startedCallback =
                [&](int64_t const queueJobId)
            {
                startedQueueJobId = static_cast<int>(queueJobId);
            },
            .progressCallback =
                [&](int64_t const queueJobId, std::wstring_view const statusDetail)
            {
                progressedQueueJobId = static_cast<int>(queueJobId);
                progressSummary = std::wstring(statusDetail);
            },
        });

    Assert::IsFalse(result.queueEmpty);
    Assert::IsTrue(result.queuedJob.has_value());
    Assert::AreEqual(77, startedQueueJobId);
    Assert::AreEqual(77, progressedQueueJobId);
    Assert::AreEqual(L"Rendering...", progressSummary.c_str());
    Assert::AreEqual(LR"(C:\state)", receivedStateRoot.c_str());
    Assert::AreEqual("gpu", receivedPreferredDevice.c_str());
    Assert::AreEqual(static_cast<uint32_t>(24), receivedVisibleHistoryJobCount);
    Assert::IsTrue(executorProvided);
    Assert::IsTrue(result.executionResult.completed);
    Assert::AreEqual(
        L"Completed queued generation for 'Atlas'.",
        result.terminalSummary.c_str());
}
}
;
}
