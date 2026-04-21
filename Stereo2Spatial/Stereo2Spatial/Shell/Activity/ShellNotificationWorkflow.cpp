#include "Shell/Activity/ShellNotificationWorkflow.h"

#include "Diagnostics/DiagnosticsService.h"

#include <winrt/Microsoft.Windows.AppNotifications.h>
#include <winrt/Microsoft.Windows.AppNotifications.Builder.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
std::optional<ShellQueueFinishedNotificationContent> BuildQueueFinishedNotificationContent(
    int const processedCount,
    int const completedCount,
    int const failedCount)
{
    if (processedCount <= 0)
    {
        return std::nullopt;
    }

    ShellQueueFinishedNotificationContent content;
    if (failedCount == 0)
    {
        content.title = L"Queue finished";
        content.detail = std::to_wstring(completedCount) +
                         (completedCount == 1 ? L" item completed." : L" items completed.");
    }
    else if (completedCount == 0)
    {
        content.title = L"Queue finished with errors";
        content.detail = std::to_wstring(failedCount) +
                         (failedCount == 1 ? L" item failed." : L" items failed.");
    }
    else
    {
        content.title = L"Queue finished";
        content.detail = std::to_wstring(completedCount) + L" completed, " +
                         std::to_wstring(failedCount) + L" failed.";
    }

    return content;
}

void ExecuteQueueFinishedNotification(
    bool const enabled,
    int const processedCount,
    int const completedCount,
    int const failedCount,
    std::function<bool()> const& notificationsSupported,
    ShellQueueFinishedNotificationShowCallback const& showNotification)
{
    if (!enabled)
    {
        return;
    }

    auto const content = BuildQueueFinishedNotificationContent(
        processedCount,
        completedCount,
        failedCount);
    if (!content.has_value())
    {
        return;
    }

    try
    {
        auto const supported =
            notificationsSupported
                ? notificationsSupported()
                : winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::IsSupported();
        if (!supported)
        {
            LogDiagnosticsWarning(
                L"queue.notification",
                L"Queue-finished notification was requested but desktop notifications are not supported.");
            return;
        }

        auto const show =
            showNotification
                ? showNotification
                : ShellQueueFinishedNotificationShowCallback(
                      [](ShellQueueFinishedNotificationContent const& notificationContent)
                      {
                          using namespace winrt::Microsoft::Windows::AppNotifications;
                          using namespace winrt::Microsoft::Windows::AppNotifications::Builder;

                          auto notification = AppNotificationBuilder()
                                                  .AddText(winrt::hstring{notificationContent.title})
                                                  .AddText(winrt::hstring{notificationContent.detail})
                                                  .BuildNotification();
                          notification.ExpiresOnReboot(true);
                          AppNotificationManager::Default().Show(notification);
                      });

        show(*content);
        LogDiagnosticsInfo(
            L"queue.notification",
            L"Queue-finished desktop notification shown.",
            content->detail);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"queue.notification",
            L"Showing the queue-finished desktop notification failed.");
    }
}
} // namespace Stereo2Spatial
