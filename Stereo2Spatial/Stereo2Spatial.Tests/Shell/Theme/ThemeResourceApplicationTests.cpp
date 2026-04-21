#include "Shell/Theme/ThemeResourceApplication.h"

#include <CppUnitTest.h>

#include <winerror.h>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ThemeResourceApplicationHarness
{
    int applyCallCount = 0;
    std::vector<std::wstring> loggedEvents;
    std::vector<std::wstring> loggedMessages;
    std::vector<std::wstring> loggedErrorKinds;

    [[nodiscard]] ::Stereo2Spatial::ShellThemeResourceApplicationContext BuildContext(
        std::function<void()> applyThemeResources)
    {
        return ::Stereo2Spatial::ShellThemeResourceApplicationContext{
            .applyThemeResources =
                [this, applyThemeResources = std::move(applyThemeResources)]()
            {
                ++applyCallCount;
                applyThemeResources();
            },
            .logHresultError =
                [this](
                    std::wstring_view const eventName,
                    std::wstring_view const message,
                    winrt::hresult_error const&)
            {
                loggedEvents.emplace_back(eventName);
                loggedMessages.emplace_back(message);
                loggedErrorKinds.emplace_back(L"hresult");
            },
            .logStdException =
                [this](
                    std::wstring_view const eventName,
                    std::wstring_view const message,
                    std::exception const&)
            {
                loggedEvents.emplace_back(eventName);
                loggedMessages.emplace_back(message);
                loggedErrorKinds.emplace_back(L"std");
            },
            .logUnknownException =
                [this](
                    std::wstring_view const eventName,
                    std::wstring_view const message)
            {
                loggedEvents.emplace_back(eventName);
                loggedMessages.emplace_back(message);
                loggedErrorKinds.emplace_back(L"unknown");
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellThemeResourceApplicationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ThemeResourceApplicationReturnsTrueOnSuccess)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ThemeResourceApplicationLogsTypedFailures)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ThemeResourceApplicationLogsUnknownFailures)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ThemeResourceApplicationReturnsTrueOnSuccess){
                                                ThemeResourceApplicationHarness harness;

auto const applied = ::Stereo2Spatial::TryApplyThemeResourcesWithDiagnostics(
    harness.BuildContext(
        []() {}),
    L"theme_preset_change");

Assert::IsTrue(applied);
Assert::AreEqual(1, harness.applyCallCount);
Assert::IsTrue(harness.loggedEvents.empty());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ThemeResourceApplicationLogsTypedFailures)
{
    ThemeResourceApplicationHarness hresultHarness;

    auto const hresultApplied = ::Stereo2Spatial::TryApplyThemeResourcesWithDiagnostics(
        hresultHarness.BuildContext(
            []()
            {
                throw winrt::hresult_error(E_FAIL, L"apply failed");
            }),
        L"theme_reset");

    Assert::IsFalse(hresultApplied);
    Assert::AreEqual(1, hresultHarness.applyCallCount);
    Assert::AreEqual(static_cast<size_t>(1), hresultHarness.loggedEvents.size());
    Assert::AreEqual(L"shell.theme.apply_failed", hresultHarness.loggedEvents[0].c_str());
    Assert::AreEqual(L"hresult", hresultHarness.loggedErrorKinds[0].c_str());
    Assert::AreEqual(
        L"Applying theme resources failed during theme_reset.",
        hresultHarness.loggedMessages[0].c_str());

    ThemeResourceApplicationHarness stdHarness;
    auto const stdApplied = ::Stereo2Spatial::TryApplyThemeResourcesWithDiagnostics(
        stdHarness.BuildContext(
            []()
            {
                throw std::runtime_error("apply failed");
            }),
        L"theme_color_update");

    Assert::IsFalse(stdApplied);
    Assert::AreEqual(1, stdHarness.applyCallCount);
    Assert::AreEqual(static_cast<size_t>(1), stdHarness.loggedEvents.size());
    Assert::AreEqual(L"shell.theme.apply_failed", stdHarness.loggedEvents[0].c_str());
    Assert::AreEqual(L"std", stdHarness.loggedErrorKinds[0].c_str());
    Assert::AreEqual(
        L"Applying theme resources failed during theme_color_update.",
        stdHarness.loggedMessages[0].c_str());
}

TEST_METHOD(ThemeResourceApplicationLogsUnknownFailures)
{
    ThemeResourceApplicationHarness harness;

    auto const applied = ::Stereo2Spatial::TryApplyThemeResourcesWithDiagnostics(
        harness.BuildContext(
            []()
            {
                throw 42;
            }),
        L"startup_theme_restore");

    Assert::IsFalse(applied);
    Assert::AreEqual(1, harness.applyCallCount);
    Assert::AreEqual(static_cast<size_t>(1), harness.loggedEvents.size());
    Assert::AreEqual(L"shell.theme.apply_failed", harness.loggedEvents[0].c_str());
    Assert::AreEqual(L"unknown", harness.loggedErrorKinds[0].c_str());
    Assert::AreEqual(
        L"Applying theme resources failed during startup_theme_restore.",
        harness.loggedMessages[0].c_str());
}
}
;
}
