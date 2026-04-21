#pragma once

#include "Shell/Navigation/ShellSectionWorkflow.h"

namespace Stereo2Spatial
{
struct ShellSectionReadAccess final
{
    void Attach(ShellViewSection* currentSectionValue) noexcept
    {
        currentSection = currentSectionValue;
    }

    [[nodiscard]] ShellViewSection const* CurrentSection() const noexcept
    {
        return currentSection;
    }

  private:
    ShellViewSection* currentSection = nullptr;
};
} // namespace Stereo2Spatial
