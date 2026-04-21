#pragma once

#include "Shell/Navigation/ShellSectionWorkflow.h"

#include <functional>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellSectionInteractionContext
{
    bool hasSettingsNamespacePrefix = false;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(ShellSectionActivationPlan const& activationPlan)> scheduleActivationFollowups;
};

void ExecuteSectionSelectionInteraction(
    ShellViewSection& currentSection,
    bool& loadFullModelInventoryInSettings,
    ShellSectionInteractionContext const& context,
    ShellViewSection section);
} // namespace Stereo2Spatial
