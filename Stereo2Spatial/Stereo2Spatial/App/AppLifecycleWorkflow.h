#pragma once

#include <exception>
#include <functional>
#include <string_view>

namespace Stereo2Spatial
{
struct AppLifecycleInteractionState
{
    bool primaryInstanceActivationHandlerRegistered = false;
    bool desktopNotificationInvokedHandlerRegistered = false;
    bool desktopNotificationsRegistered = false;
    bool shutdownCompleted = false;
};

struct AppDesktopNotificationWorkflowContext
{
    std::function<bool()> notificationsSupported;
    std::function<void()> registerDesktopNotificationInvokedHandler;
    std::function<void()> registerDesktopNotifications;
    std::function<void(std::wstring_view eventName, std::wstring_view message)> logInfo;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view eventName,
        std::wstring_view message)>
        reportFailure;
};

struct AppLifecycleShutdownContext
{
    std::function<void()> unregisterPrimaryInstanceActivationHandler;
    std::function<void()> unregisterDesktopNotificationInvokedHandler;
    std::function<bool()> notificationsSupported;
    std::function<void()> unregisterDesktopNotifications;
    std::function<void(std::wstring_view eventName, std::wstring_view message)> logInfo;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view eventName,
        std::wstring_view message)>
        reportFailure;
    std::function<void()> clearInterruptedWorkloadBreadcrumbs;
    std::function<void()> shutdownDiagnostics;
};

void MarkPrimaryInstanceActivationHandlerRegistered(
    AppLifecycleInteractionState& state) noexcept;
void ExecuteRegisterDesktopNotifications(
    AppLifecycleInteractionState& state,
    AppDesktopNotificationWorkflowContext const& context);
void ExecuteAppLifecycleShutdown(
    AppLifecycleInteractionState& state,
    AppLifecycleShutdownContext const& context) noexcept;
} // namespace Stereo2Spatial
