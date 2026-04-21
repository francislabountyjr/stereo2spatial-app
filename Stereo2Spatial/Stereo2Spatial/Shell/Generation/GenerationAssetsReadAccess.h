#pragma once

#include "Shell/Generation/GenerationAssetsDomainState.h"

namespace Stereo2Spatial
{
struct ShellGenerationAssetsReadAccess final
{
    void Attach(ShellGenerationAssetsDomainState* generationAssetsDomainState) noexcept
    {
        m_generationAssetsDomainState = generationAssetsDomainState;
    }

    [[nodiscard]] ShellGenerationAssetsDomainState const* GenerationAssetsDomainState() const noexcept
    {
        return m_generationAssetsDomainState;
    }

  private:
    ShellGenerationAssetsDomainState* m_generationAssetsDomainState = nullptr;
};
} // namespace Stereo2Spatial
