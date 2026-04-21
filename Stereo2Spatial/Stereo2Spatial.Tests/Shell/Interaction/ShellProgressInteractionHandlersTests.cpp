#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

#include <CppUnitTest.h>

#include <memory>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ProgressInteractionHarness
{
    std::shared_ptr<::Stereo2Spatial::ShellProgressInteractionState> state =
        std::make_shared<::Stereo2Spatial::ShellProgressInteractionState>();
    int armProgressFlushTimerCount = 0;
    int stopActionSummaryTimerCount = 0;
    int startActionSummaryTimerCount = 0;
    std::vector<std::pair<int64_t, std::wstring>> queueSummaryUpdates;
    std::vector<std::wstring> raisedPropertyNames;

    [[nodiscard]] ::Stereo2Spatial::ShellProgressInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellProgressInteractionContext{
            .armProgressFlushTimer =
                [this]()
            {
                ++armProgressFlushTimerCount;
            },
            .updateLibraryQueueItemSummary =
                [this](int64_t const queueJobId, std::wstring_view const summary)
            {
                queueSummaryUpdates.emplace_back(queueJobId, std::wstring(summary));
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyNames.emplace_back(propertyName);
            },
            .stopActionSummaryTimer =
                [this]()
            {
                ++stopActionSummaryTimerCount;
            },
            .startActionSummaryTimer =
                [this]()
            {
                ++startActionSummaryTimerCount;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellProgressInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(QueueCoalescedQueueSummaryUpdateArmsFlushOnceAndFlushesLatestSummaries)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ClearPendingQueueSummaryUpdateRemovesPendingEntry)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(UpdateActionSummaryPresentationPublishesPropertiesAndControlsTimer)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(QueueCoalescedQueueSummaryUpdateArmsFlushOnceAndFlushesLatestSummaries){
                                                ProgressInteractionHarness harness;
auto const context = harness.BuildContext();

::Stereo2Spatial::QueueCoalescedQueueSummaryUpdate(
    harness.state,
    context,
    41,
    L"Queued");
::Stereo2Spatial::QueueCoalescedQueueSummaryUpdate(
    harness.state,
    context,
    41,
    L"Running");
::Stereo2Spatial::QueueCoalescedQueueSummaryUpdate(
    harness.state,
    context,
    42,
    L"Completed");

Assert::AreEqual(1, harness.armProgressFlushTimerCount);

::Stereo2Spatial::FlushCoalescedQueueSummaryUpdates(
    harness.state,
    context);

Assert::AreEqual(size_t{2}, harness.queueSummaryUpdates.size());
Assert::AreEqual(int64_t{41}, harness.queueSummaryUpdates[0].first);
Assert::AreEqual(L"Running", harness.queueSummaryUpdates[0].second.c_str());
Assert::AreEqual(int64_t{42}, harness.queueSummaryUpdates[1].first);
Assert::AreEqual(L"Completed", harness.queueSummaryUpdates[1].second.c_str());
Assert::IsFalse(::Stereo2Spatial::HasActionSummary(harness.state));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ClearPendingQueueSummaryUpdateRemovesPendingEntry)
{
    ProgressInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::QueueCoalescedQueueSummaryUpdate(
        harness.state,
        context,
        99,
        L"Running");
    ::Stereo2Spatial::ClearPendingQueueSummaryUpdate(
        harness.state,
        99);
    ::Stereo2Spatial::FlushCoalescedQueueSummaryUpdates(
        harness.state,
        context);

    Assert::AreEqual(size_t{0}, harness.queueSummaryUpdates.size());
}

TEST_METHOD(UpdateActionSummaryPresentationPublishesPropertiesAndControlsTimer)
{
    ProgressInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::UpdateActionSummaryPresentation(
        harness.state,
        context,
        L"Exporting diagnostics...");

    Assert::AreEqual(1, harness.stopActionSummaryTimerCount);
    Assert::AreEqual(1, harness.startActionSummaryTimerCount);
    Assert::AreEqual(size_t{2}, harness.raisedPropertyNames.size());
    Assert::AreEqual(L"LastActionSummary", harness.raisedPropertyNames[0].c_str());
    Assert::AreEqual(L"HasActionSummary", harness.raisedPropertyNames[1].c_str());
    Assert::AreEqual(
        L"Exporting diagnostics...",
        std::wstring(::Stereo2Spatial::CurrentActionSummary(harness.state)).c_str());
    Assert::IsTrue(::Stereo2Spatial::HasActionSummary(harness.state));

    ::Stereo2Spatial::UpdateActionSummaryPresentation(
        harness.state,
        context,
        L"");

    Assert::AreEqual(2, harness.stopActionSummaryTimerCount);
    Assert::AreEqual(1, harness.startActionSummaryTimerCount);
    Assert::IsFalse(::Stereo2Spatial::HasActionSummary(harness.state));
}
}
;
}
