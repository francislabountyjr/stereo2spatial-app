#pragma once

#include "Shell/Catalog/CatalogDomainState.h"

namespace Stereo2Spatial
{
struct ShellCatalogReadAccess final
{
    void Attach(ShellCatalogDomainState* catalogDomainState) noexcept
    {
        m_catalogDomainState = catalogDomainState;
    }

    [[nodiscard]] ShellCatalogDomainState const* CatalogDomainState() const noexcept
    {
        return m_catalogDomainState;
    }

  private:
    ShellCatalogDomainState* m_catalogDomainState = nullptr;
};
} // namespace Stereo2Spatial
