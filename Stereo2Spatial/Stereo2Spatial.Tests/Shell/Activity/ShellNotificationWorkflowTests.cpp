#include "Shell/Activity/ShellNotificationWorkflow.h"

#include <CppUnitTest.h>

#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellNotificationWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(QueueFinishedNotificationContentSummarizesTerminalOutcomes)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueFinishedNotificationHonorsSettingAndSupport)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueFinishedNotificationSwallowsShowFailures)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(QueueFinishedNotificationContentSummarizesTerminalOutcomes){
                                                auto const completedOnly = BuildQueueFinishedNotificationContent(2, 2, 0);
Assert::IsTrue(completedOnly.has_value());
Assert::AreEqual(L"Queue finished", completedOnly->title.c_str());
Assert::AreEqual(L"2 items completed.", completedOnly->detail.c_str());

auto const failedOnly = BuildQueueFinishedNotificationContent(1, 0, 1);
Assert::IsTrue(failedOnly.has_value());
Assert::AreEqual(L"Queue finished with errors", failedOnly->title.c_str());
Assert::AreEqual(L"1 item failed.", failedOnly->detail.c_str());

auto const mixed = BuildQueueFinishedNotificationContent(3, 2, 1);
Assert::IsTrue(mixed.has_value());
Assert::AreEqual(L"Queue finished", mixed->title.c_str());
Assert::AreEqual(L"2 completed, 1 failed.", mixed->detail.c_str());

Assert::IsFalse(BuildQueueFinishedNotificationContent(0, 0, 0).has_value());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteQueueFinishedNotificationHonorsSettingAndSupport)
{
    int showCount = 0;
    ShellQueueFinishedNotificationContent shownContent;

    ExecuteQueueFinishedNotification(
        false,
        1,
        1,
        0,
        []()
        {
            return true;
        },
        [&](ShellQueueFinishedNotificationContent const& content)
        {
            ++showCount;
            shownContent = content;
        });
    Assert::AreEqual(0, showCount);

    ExecuteQueueFinishedNotification(
        true,
        1,
        1,
        0,
        []()
        {
            return false;
        },
        [&](ShellQueueFinishedNotificationContent const&)
        {
            ++showCount;
        });
    Assert::AreEqual(0, showCount);

    ExecuteQueueFinishedNotification(
        true,
        2,
        2,
        0,
        []()
        {
            return true;
        },
        [&](ShellQueueFinishedNotificationContent const& content)
        {
            ++showCount;
            shownContent = content;
        });
    Assert::AreEqual(1, showCount);
    Assert::AreEqual(L"Queue finished", shownContent.title.c_str());
    Assert::AreEqual(L"2 items completed.", shownContent.detail.c_str());
}

TEST_METHOD(ExecuteQueueFinishedNotificationSwallowsShowFailures)
{
    ExecuteQueueFinishedNotification(
        true,
        1,
        1,
        0,
        []()
        {
            return true;
        },
        [](ShellQueueFinishedNotificationContent const&)
        {
            throw std::runtime_error("show failed");
        });
}
}
;
}
