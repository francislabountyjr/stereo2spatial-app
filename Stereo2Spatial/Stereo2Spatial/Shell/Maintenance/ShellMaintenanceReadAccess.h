#pragma once

#include "Shell/Maintenance/ShellMaintenanceOperationState.h"

namespace Stereo2Spatial
{
struct ShellMaintenanceReadAccess final
{
    void Attach(ShellMaintenanceOperationState* maintenanceOperationState) noexcept
    {
        m_maintenanceOperationState = maintenanceOperationState;
    }

    [[nodiscard]] ShellMaintenanceOperationState const* MaintenanceOperationState() const noexcept
    {
        return m_maintenanceOperationState;
    }

  private:
    ShellMaintenanceOperationState* m_maintenanceOperationState = nullptr;
};
} // namespace Stereo2Spatial
