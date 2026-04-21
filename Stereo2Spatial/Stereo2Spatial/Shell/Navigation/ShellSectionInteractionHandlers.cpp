#include "pch.h"
#include "Shell/Navigation/ShellSectionInteractionHandlers.h"

namespace
{
constexpr std::wstring_view kSectionPropertyNames[] = {
    L"CurrentSectionSubtitle",
    L"CurrentSectionHeading",
    L"IsLibrarySectionVisible",
    L"IsQueueSectionVisible",
    L"IsHistorySectionVisible",
    L"IsAboutSectionVisible",
    L"IsSettingsSectionVisible",
};
}

namespace Stereo2Spatial
{
void ExecuteSectionSelectionInteraction(
    ShellViewSection& currentSection,
    bool& loadFullModelInventoryInSettings,
    ShellSectionInteractionContext const& context,
    ShellViewSection const section)
{
    currentSection = section;
    auto const activationPlan = BuildShellSectionActivationPlan(
        section,
        context.hasSettingsNamespacePrefix);
    if (activationPlan.clearSettingsInventoryExpansion)
    {
        loadFullModelInventoryInSettings = false;
    }

    if (context.raisePropertyChanged)
    {
        for (auto const propertyName : kSectionPropertyNames)
        {
            context.raisePropertyChanged(propertyName);
        }
    }

    if (context.scheduleActivationFollowups)
    {
        context.scheduleActivationFollowups(activationPlan);
    }
}
} // namespace Stereo2Spatial
