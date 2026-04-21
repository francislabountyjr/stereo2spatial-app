#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct ActiveWorkloadBreadcrumb
{
    std::wstring workloadId;
    std::wstring kind;
    std::wstring driver;
    std::wstring title;
    std::wstring path;
};

struct InterruptedWorkloadRecoverySummary
{
    int generationCount = 0;
    int playbackCount = 0;
    std::vector<ActiveWorkloadBreadcrumb> breadcrumbs;

    [[nodiscard]] bool empty() const noexcept
    {
        return breadcrumbs.empty();
    }
};

class ScopedActiveWorkloadBreadcrumb
{
  public:
    ScopedActiveWorkloadBreadcrumb(
        std::wstring_view stateRootPath,
        ActiveWorkloadBreadcrumb const& breadcrumb);
    ~ScopedActiveWorkloadBreadcrumb() noexcept;

    ScopedActiveWorkloadBreadcrumb(ScopedActiveWorkloadBreadcrumb const&) = delete;
    ScopedActiveWorkloadBreadcrumb& operator=(ScopedActiveWorkloadBreadcrumb const&) = delete;

    ScopedActiveWorkloadBreadcrumb(ScopedActiveWorkloadBreadcrumb&& other) noexcept;
    ScopedActiveWorkloadBreadcrumb& operator=(ScopedActiveWorkloadBreadcrumb&& other) noexcept;

    void Clear() noexcept;

  private:
    std::wstring m_stateRootPath;
    std::wstring m_workloadId;
    bool m_active = false;
};

void RecordActiveWorkloadBreadcrumb(
    std::wstring_view stateRootPath,
    ActiveWorkloadBreadcrumb const& breadcrumb);
void ClearActiveWorkloadBreadcrumb(
    std::wstring_view stateRootPath,
    std::wstring_view workloadId) noexcept;
void ClearAllActiveWorkloadBreadcrumbs(std::wstring_view stateRootPath) noexcept;
InterruptedWorkloadRecoverySummary ConsumeInterruptedWorkloadBreadcrumbs(
    std::wstring_view stateRootPath);
std::wstring BuildInterruptedWorkloadRecoveryUserSummary(
    InterruptedWorkloadRecoverySummary const& summary);
std::wstring BuildInterruptedWorkloadRecoveryLogDetails(
    InterruptedWorkloadRecoverySummary const& summary);
} // namespace Stereo2Spatial
