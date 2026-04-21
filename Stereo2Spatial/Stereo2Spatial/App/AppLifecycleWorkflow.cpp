#include "pch.h"
#include "AppLifecycleWorkflow.h"

namespace
{
void LogInfo(
    std::function<void(std::wstring_view, std::wstring_view)> const& logInfo,
    std::wstring_view const eventName,
    std::wstring_view const message)
{
    if (logInfo)
    {
        logInfo(eventName, message);
    }
}

void ReportFailure(
    std::function<void(std::exception_ptr const&, std::wstring_view, std::wstring_view)> const& reportFailure,
    std::exception_ptr const& error,
    std::wstring_view const eventName,
    std::wstring_view const message)
{
    if (reportFailure)
    {
        reportFailure(error, eventName, message);
    }
}
} // namespace

namespace Stereo2Spatial
{
void MarkPrimaryInstanceActivationHandlerRegistered(
    AppLifecycleInteractionState& state) noexcept
{
    state.primaryInstanceActivationHandlerRegistered = true;
}

void ExecuteRegisterDesktopNotifications(
    AppLifecycleInteractionState& state,
    AppDesktopNotificationWorkflowContext const& context)
{
    if (state.shutdownCompleted || state.desktopNotificationsRegistered)
    {
        return;
    }

    try
    {
        if (!context.notificationsSupported || !context.notificationsSupported())
        {
            return;
        }

        if (context.registerDesktopNotificationInvokedHandler &&
            !state.desktopNotificationInvokedHandlerRegistered)
        {
            context.registerDesktopNotificationInvokedHandler();
            state.desktopNotificationInvokedHandlerRegistered = true;
        }

        if (!context.registerDesktopNotifications)
        {
            return;
        }

        context.registerDesktopNotifications();
        state.desktopNotificationsRegistered = true;
        LogInfo(
            context.logInfo,
            L"notifications.register",
            L"Desktop notifications registered.");
    }
    catch (...)
    {
        ReportFailure(
            context.reportFailure,
            std::current_exception(),
            L"notifications.register",
            L"Failed to register desktop notifications.");
    }
}

void ExecuteAppLifecycleShutdown(
    AppLifecycleInteractionState& state,
    AppLifecycleShutdownContext const& context) noexcept
{
    if (state.shutdownCompleted)
    {
        return;
    }

    state.shutdownCompleted = true;

    if (state.primaryInstanceActivationHandlerRegistered)
    {
        try
        {
            if (context.unregisterPrimaryInstanceActivationHandler)
            {
                context.unregisterPrimaryInstanceActivationHandler();
            }
        }
        catch (...)
        {
            ReportFailure(
                context.reportFailure,
                std::current_exception(),
                L"app.primary_activation_unregister",
                L"Failed to unregister the primary app-instance activation handler during shutdown.");
        }

        state.primaryInstanceActivationHandlerRegistered = false;
    }

    if (state.desktopNotificationInvokedHandlerRegistered)
    {
        try
        {
            if (context.unregisterDesktopNotificationInvokedHandler)
            {
                context.unregisterDesktopNotificationInvokedHandler();
            }
        }
        catch (...)
        {
            ReportFailure(
                context.reportFailure,
                std::current_exception(),
                L"notifications.handler_unregister",
                L"Failed to unregister the desktop-notification activation handler during shutdown.");
        }

        state.desktopNotificationInvokedHandlerRegistered = false;
    }

    LogInfo(
        context.logInfo,
        L"app.shutdown",
        L"Application shutting down.");

    if (state.desktopNotificationsRegistered)
    {
        try
        {
            if (context.notificationsSupported &&
                context.notificationsSupported() &&
                context.unregisterDesktopNotifications)
            {
                context.unregisterDesktopNotifications();
                LogInfo(
                    context.logInfo,
                    L"notifications.unregister",
                    L"Desktop notifications unregistered.");
            }
        }
        catch (...)
        {
            ReportFailure(
                context.reportFailure,
                std::current_exception(),
                L"notifications.unregister",
                L"Failed to unregister desktop notifications.");
        }

        state.desktopNotificationsRegistered = false;
    }

    if (context.clearInterruptedWorkloadBreadcrumbs)
    {
        try
        {
            context.clearInterruptedWorkloadBreadcrumbs();
        }
        catch (...)
        {
            ReportFailure(
                context.reportFailure,
                std::current_exception(),
                L"app.workload_breadcrumbs_clear",
                L"Failed to clear interrupted workload breadcrumbs during shutdown.");
        }
    }

    if (context.shutdownDiagnostics)
    {
        try
        {
            context.shutdownDiagnostics();
        }
        catch (...)
        {
            ReportFailure(
                context.reportFailure,
                std::current_exception(),
                L"diagnostics.shutdown",
                L"Failed to shut down diagnostics during shutdown.");
        }
    }
}
} // namespace Stereo2Spatial
