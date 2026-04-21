#include "TestSupport.h"

#include "AppLifecycleWorkflow.h"

#include <CppUnitTest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct AppLifecycleHarness
{
    int notificationsSupportedCount = 0;
    int registerDesktopNotificationInvokedHandlerCount = 0;
    int registerDesktopNotificationsCount = 0;
    int unregisterDesktopNotificationInvokedHandlerCount = 0;
    int unregisterDesktopNotificationsCount = 0;
    int unregisterPrimaryInstanceActivationHandlerCount = 0;
    int clearInterruptedWorkloadBreadcrumbsCount = 0;
    int shutdownDiagnosticsCount = 0;
    int failureCount = 0;
    std::vector<std::pair<std::wstring, std::wstring>> infoLogs;
    std::vector<std::pair<std::wstring, std::wstring>> failureLogs;
    bool notificationsSupported = true;
    bool throwOnRegisterDesktopNotificationInvokedHandler = false;
    bool throwOnRegisterDesktopNotifications = false;
    bool throwOnUnregisterDesktopNotificationInvokedHandler = false;
    bool throwOnUnregisterDesktopNotifications = false;
    bool throwOnUnregisterPrimaryInstanceActivationHandler = false;
    bool throwOnShutdownDiagnostics = false;

    [[nodiscard]] ::Stereo2Spatial::AppDesktopNotificationWorkflowContext BuildDesktopNotificationContext()
    {
        return ::Stereo2Spatial::AppDesktopNotificationWorkflowContext{
            .notificationsSupported =
                [this]()
            {
                ++notificationsSupportedCount;
                return notificationsSupported;
            },
            .registerDesktopNotificationInvokedHandler =
                [this]()
            {
                ++registerDesktopNotificationInvokedHandlerCount;
                if (throwOnRegisterDesktopNotificationInvokedHandler)
                {
                    throw std::runtime_error("notification invoked handler register failed");
                }
            },
            .registerDesktopNotifications =
                [this]()
            {
                ++registerDesktopNotificationsCount;
                if (throwOnRegisterDesktopNotifications)
                {
                    throw std::runtime_error("register failed");
                }
            },
            .logInfo =
                [this](std::wstring_view const eventName, std::wstring_view const message)
            {
                infoLogs.emplace_back(eventName, message);
            },
            .reportFailure =
                [this](
                    std::exception_ptr const& error,
                    std::wstring_view const eventName,
                    std::wstring_view const message)
            {
                Assert::IsTrue(error != nullptr);
                ++failureCount;
                failureLogs.emplace_back(eventName, message);
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::AppLifecycleShutdownContext BuildShutdownContext()
    {
        return ::Stereo2Spatial::AppLifecycleShutdownContext{
            .unregisterPrimaryInstanceActivationHandler =
                [this]()
            {
                ++unregisterPrimaryInstanceActivationHandlerCount;
                if (throwOnUnregisterPrimaryInstanceActivationHandler)
                {
                    throw std::runtime_error("activation unregister failed");
                }
            },
            .unregisterDesktopNotificationInvokedHandler =
                [this]()
            {
                ++unregisterDesktopNotificationInvokedHandlerCount;
                if (throwOnUnregisterDesktopNotificationInvokedHandler)
                {
                    throw std::runtime_error("notification handler unregister failed");
                }
            },
            .notificationsSupported =
                [this]()
            {
                ++notificationsSupportedCount;
                return notificationsSupported;
            },
            .unregisterDesktopNotifications =
                [this]()
            {
                ++unregisterDesktopNotificationsCount;
                if (throwOnUnregisterDesktopNotifications)
                {
                    throw std::runtime_error("notification unregister failed");
                }
            },
            .logInfo =
                [this](std::wstring_view const eventName, std::wstring_view const message)
            {
                infoLogs.emplace_back(eventName, message);
            },
            .reportFailure =
                [this](
                    std::exception_ptr const& error,
                    std::wstring_view const eventName,
                    std::wstring_view const message)
            {
                Assert::IsTrue(error != nullptr);
                ++failureCount;
                failureLogs.emplace_back(eventName, message);
            },
            .clearInterruptedWorkloadBreadcrumbs =
                [this]()
            {
                ++clearInterruptedWorkloadBreadcrumbsCount;
            },
            .shutdownDiagnostics =
                [this]()
            {
                ++shutdownDiagnosticsCount;
                if (throwOnShutdownDiagnostics)
                {
                    throw std::runtime_error("diagnostics shutdown failed");
                }
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(AppLifecycleWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRegisterDesktopNotificationsTracksRegistrationAndSkipsDuplicates)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRegisterDesktopNotificationsReportsFailuresWithoutTrackingRegistration)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteAppLifecycleShutdownReleasesActivationAndNotificationsOnce)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteAppLifecycleShutdownReleasesNotificationHandlerWithoutNotificationRegistration)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteAppLifecycleShutdownReportsActivationReleaseFailuresAndStillShutsDown)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteAppLifecycleShutdownReportsDiagnosticsShutdownFailures)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(ExecuteRegisterDesktopNotificationsTracksRegistrationAndSkipsDuplicates){
                                                                                    AppLifecycleHarness harness;
::Stereo2Spatial::AppLifecycleInteractionState state;

::Stereo2Spatial::ExecuteRegisterDesktopNotifications(
    state,
    harness.BuildDesktopNotificationContext());
::Stereo2Spatial::ExecuteRegisterDesktopNotifications(
    state,
    harness.BuildDesktopNotificationContext());

Assert::AreEqual(1, harness.notificationsSupportedCount);
Assert::AreEqual(1, harness.registerDesktopNotificationInvokedHandlerCount);
Assert::AreEqual(1, harness.registerDesktopNotificationsCount);
Assert::AreEqual(0, harness.failureCount);
Assert::AreEqual(size_t{1}, harness.infoLogs.size());
Assert::AreEqual(L"notifications.register", harness.infoLogs[0].first.c_str());
Assert::IsTrue(state.desktopNotificationInvokedHandlerRegistered);
Assert::IsTrue(state.desktopNotificationsRegistered);
Assert::IsFalse(state.shutdownCompleted);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteRegisterDesktopNotificationsReportsFailuresWithoutTrackingRegistration)
{
    AppLifecycleHarness harness;
    harness.throwOnRegisterDesktopNotifications = true;
    ::Stereo2Spatial::AppLifecycleInteractionState state;

    ::Stereo2Spatial::ExecuteRegisterDesktopNotifications(
        state,
        harness.BuildDesktopNotificationContext());

    Assert::AreEqual(1, harness.notificationsSupportedCount);
    Assert::AreEqual(1, harness.registerDesktopNotificationInvokedHandlerCount);
    Assert::AreEqual(1, harness.registerDesktopNotificationsCount);
    Assert::AreEqual(1, harness.failureCount);
    Assert::AreEqual(size_t{1}, harness.failureLogs.size());
    Assert::AreEqual(L"notifications.register", harness.failureLogs[0].first.c_str());
    Assert::IsTrue(state.desktopNotificationInvokedHandlerRegistered);
    Assert::IsFalse(state.desktopNotificationsRegistered);
}

TEST_METHOD(ExecuteAppLifecycleShutdownReleasesActivationAndNotificationsOnce)
{
    AppLifecycleHarness harness;
    ::Stereo2Spatial::AppLifecycleInteractionState state;
    ::Stereo2Spatial::MarkPrimaryInstanceActivationHandlerRegistered(state);
    state.desktopNotificationInvokedHandlerRegistered = true;
    state.desktopNotificationsRegistered = true;

    auto const shutdownContext = harness.BuildShutdownContext();

    ::Stereo2Spatial::ExecuteAppLifecycleShutdown(state, shutdownContext);
    ::Stereo2Spatial::ExecuteAppLifecycleShutdown(state, shutdownContext);

    Assert::AreEqual(1, harness.unregisterPrimaryInstanceActivationHandlerCount);
    Assert::AreEqual(1, harness.unregisterDesktopNotificationInvokedHandlerCount);
    Assert::AreEqual(1, harness.notificationsSupportedCount);
    Assert::AreEqual(1, harness.unregisterDesktopNotificationsCount);
    Assert::AreEqual(1, harness.clearInterruptedWorkloadBreadcrumbsCount);
    Assert::AreEqual(1, harness.shutdownDiagnosticsCount);
    Assert::AreEqual(0, harness.failureCount);
    Assert::AreEqual(size_t{2}, harness.infoLogs.size());
    Assert::AreEqual(L"app.shutdown", harness.infoLogs[0].first.c_str());
    Assert::AreEqual(L"notifications.unregister", harness.infoLogs[1].first.c_str());
    Assert::IsFalse(state.primaryInstanceActivationHandlerRegistered);
    Assert::IsFalse(state.desktopNotificationInvokedHandlerRegistered);
    Assert::IsFalse(state.desktopNotificationsRegistered);
    Assert::IsTrue(state.shutdownCompleted);
}

TEST_METHOD(ExecuteAppLifecycleShutdownReleasesNotificationHandlerWithoutNotificationRegistration)
{
    AppLifecycleHarness harness;
    ::Stereo2Spatial::AppLifecycleInteractionState state;
    state.desktopNotificationInvokedHandlerRegistered = true;

    ::Stereo2Spatial::ExecuteAppLifecycleShutdown(
        state,
        harness.BuildShutdownContext());

    Assert::AreEqual(1, harness.unregisterDesktopNotificationInvokedHandlerCount);
    Assert::AreEqual(0, harness.notificationsSupportedCount);
    Assert::AreEqual(0, harness.unregisterDesktopNotificationsCount);
    Assert::AreEqual(0, harness.failureCount);
    Assert::IsFalse(state.desktopNotificationInvokedHandlerRegistered);
    Assert::IsTrue(state.shutdownCompleted);
}

TEST_METHOD(ExecuteAppLifecycleShutdownReportsActivationReleaseFailuresAndStillShutsDown)
{
    AppLifecycleHarness harness;
    harness.throwOnUnregisterPrimaryInstanceActivationHandler = true;
    ::Stereo2Spatial::AppLifecycleInteractionState state;
    ::Stereo2Spatial::MarkPrimaryInstanceActivationHandlerRegistered(state);

    ::Stereo2Spatial::ExecuteAppLifecycleShutdown(
        state,
        harness.BuildShutdownContext());

    Assert::AreEqual(1, harness.unregisterPrimaryInstanceActivationHandlerCount);
    Assert::AreEqual(1, harness.clearInterruptedWorkloadBreadcrumbsCount);
    Assert::AreEqual(1, harness.shutdownDiagnosticsCount);
    Assert::AreEqual(1, harness.failureCount);
    Assert::AreEqual(size_t{1}, harness.failureLogs.size());
    Assert::AreEqual(L"app.primary_activation_unregister", harness.failureLogs[0].first.c_str());
    Assert::AreEqual(size_t{1}, harness.infoLogs.size());
    Assert::AreEqual(L"app.shutdown", harness.infoLogs[0].first.c_str());
    Assert::IsFalse(state.primaryInstanceActivationHandlerRegistered);
    Assert::IsTrue(state.shutdownCompleted);
}

TEST_METHOD(ExecuteAppLifecycleShutdownReportsDiagnosticsShutdownFailures)
{
    AppLifecycleHarness harness;
    harness.throwOnShutdownDiagnostics = true;
    ::Stereo2Spatial::AppLifecycleInteractionState state;

    ::Stereo2Spatial::ExecuteAppLifecycleShutdown(
        state,
        harness.BuildShutdownContext());

    Assert::AreEqual(1, harness.shutdownDiagnosticsCount);
    Assert::AreEqual(1, harness.failureCount);
    Assert::AreEqual(size_t{1}, harness.failureLogs.size());
    Assert::AreEqual(L"diagnostics.shutdown", harness.failureLogs[0].first.c_str());
    Assert::IsTrue(state.shutdownCompleted);
}
}
;
}
