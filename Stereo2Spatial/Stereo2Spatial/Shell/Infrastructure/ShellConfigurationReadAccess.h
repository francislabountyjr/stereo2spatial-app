#pragma once

#include "Shell/Infrastructure/ShellConfigurationDomainState.h"

namespace Stereo2Spatial
{
struct ShellConfigurationReadAccess final
{
    void Attach(ShellConfigurationDomainState* configurationDomainState) noexcept
    {
        m_configurationDomainState = configurationDomainState;
    }

    [[nodiscard]] ShellConfigurationDomainState const* ConfigurationDomainState() const noexcept
    {
        return m_configurationDomainState;
    }

  private:
    ShellConfigurationDomainState* m_configurationDomainState = nullptr;
};
} // namespace Stereo2Spatial
