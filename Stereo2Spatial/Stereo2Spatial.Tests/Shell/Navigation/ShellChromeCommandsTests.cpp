#include "Shell/Navigation/ShellChromeCommands.h"

#include <CppUnitTest.h>

#include "Shell/Refresh/RefreshCoordinator.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Snapshot/SnapshotRefreshCommands.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ChromeCommandHarness
{
    ::Stereo2Spatial::ShellChromeCommandAdapter adapter;
    ::Stereo2Spatial::ShellRefreshCoordinator refreshCoordinator;
    std::wstring mutatedSearchQuery;
    std::wstring actionSummary;
    int queuedScheduleCount = 0;

    ChromeCommandHarness()
    {
        adapter.AttachSearchQueryMutationHandler(
            [this](std::wstring normalizedQuery)
            {
                mutatedSearchQuery = std::move(normalizedQuery);
            });
        adapter.AttachRefreshInteractionContextFactory(
            [this]()
            {
                return ::Stereo2Spatial::ShellRefreshInteractionContext{
                    .buildRefreshSchedulerContext =
                        [this]()
                    {
                        return ::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext{
                            .refreshCoordinator = refreshCoordinator,
                            .hasLoadedSnapshot = []()
                            { return false; },
                            .scheduleQueuedRefresh =
                                [this]()
                            {
                                ++queuedScheduleCount;
                            },
                            .refreshSnapshotAsync = []() {},
                            .reprojectSnapshotAsync = []() {},
                        };
                    },
                    .restartRefreshTimer = []()
                    { return true; },
                    .updateActionSummary =
                        [this](winrt::hstring const& summary)
                    {
                        actionSummary = summary.c_str();
                    },
                };
            });
        adapter.AttachActionSummaryHandler(
            [this](winrt::hstring const& summary)
            {
                actionSummary = summary.c_str();
            });
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellChromeCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SubmitSearchQueryNormalizesTextQueuesRefreshAndPublishesSummary)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SubmitSearchQueryClearsActionSummaryForBlankSearch)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(SubmitSearchQueryNormalizesTextQueuesRefreshAndPublishesSummary){
                                    ChromeCommandHarness harness;

harness.adapter.SubmitSearchQuery(L"  Atlas   Mix  ");

Assert::AreEqual(L"  atlas   mix  ", harness.mutatedSearchQuery.c_str());
Assert::AreEqual(1, harness.queuedScheduleCount);
Assert::IsTrue(harness.refreshCoordinator.HasPendingReload());
Assert::AreEqual(L"Showing results for:   Atlas   Mix  .", harness.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SubmitSearchQueryClearsActionSummaryForBlankSearch)
{
    ChromeCommandHarness harness;

    harness.adapter.SubmitSearchQuery(L"   ");

    Assert::AreEqual(L"   ", harness.mutatedSearchQuery.c_str());
    Assert::AreEqual(1, harness.queuedScheduleCount);
    Assert::IsTrue(harness.refreshCoordinator.HasPendingReload());
    Assert::AreEqual(L"Showing results for:    .", harness.actionSummary.c_str());
}
}
;
}
