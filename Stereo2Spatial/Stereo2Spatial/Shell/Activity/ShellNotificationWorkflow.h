#pragma once

#include <functional>
#include <optional>
#include <string>

namespace Stereo2Spatial
{
struct ShellQueueFinishedNotificationContent
{
    std::wstring title;
    std::wstring detail;
};

using ShellQueueFinishedNotificationShowCallback =
    std::function<void(ShellQueueFinishedNotificationContent const&)>;

[[nodiscard]] std::optional<ShellQueueFinishedNotificationContent> BuildQueueFinishedNotificationContent(
    int processedCount,
    int completedCount,
    int failedCount);
void ExecuteQueueFinishedNotification(
    bool enabled,
    int processedCount,
    int completedCount,
    int failedCount,
    std::function<bool()> const& notificationsSupported = {},
    ShellQueueFinishedNotificationShowCallback const& showNotification = {});
} // namespace Stereo2Spatial
