#include "Shell/Navigation/ShellSectionWorkflow.h"

namespace Stereo2Spatial
{
ShellSectionPresentation BuildShellSectionPresentation(
    ShellViewSection const section)
{
    ShellSectionPresentation presentation;
    switch (section)
    {
    case ShellViewSection::Library:
        presentation.subtitle = L"Music library";
        presentation.heading = L"Library";
        presentation.libraryVisible = true;
        break;
    case ShellViewSection::Queue:
        presentation.subtitle = L"Generation queue";
        presentation.heading = L"Queue";
        presentation.queueVisible = true;
        break;
    case ShellViewSection::History:
        presentation.subtitle = L"Recent activity";
        presentation.heading = L"Activity";
        presentation.historyVisible = true;
        break;
    case ShellViewSection::About:
        presentation.subtitle = L"Project details";
        presentation.heading = L"About";
        presentation.aboutVisible = true;
        break;
    case ShellViewSection::Settings:
        presentation.subtitle = L"Settings";
        presentation.heading = L"Settings";
        presentation.settingsVisible = true;
        break;
    default:
        presentation.subtitle = L"Stereo2Spatial";
        presentation.heading = L"Stereo2Spatial";
        break;
    }

    return presentation;
}

ShellSectionActivationPlan BuildShellSectionActivationPlan(
    ShellViewSection const section,
    bool const hasSettingsNamespacePrefix)
{
    ShellSectionActivationPlan plan;
    plan.clearSettingsInventoryExpansion = section != ShellViewSection::Settings;
    plan.queueThemeVisualProbe = hasSettingsNamespacePrefix;
    return plan;
}
} // namespace Stereo2Spatial
