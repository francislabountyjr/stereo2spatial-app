#pragma once

#include <memory>

#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

namespace Stereo2Spatial
{
class ShellProgressReadAccess final
{
  public:
    void Attach(std::shared_ptr<ShellProgressInteractionState> const& progressInteractionState) noexcept
    {
        m_progressInteractionState = progressInteractionState;
    }

    [[nodiscard]] std::shared_ptr<ShellProgressInteractionState> ProgressInteractionState() const noexcept
    {
        return m_progressInteractionState.lock();
    }

  private:
    std::weak_ptr<ShellProgressInteractionState> m_progressInteractionState;
};
} // namespace Stereo2Spatial
