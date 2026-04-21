#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Navigation/ShellSectionInteractionHandlers.h"

#include <winrt/Microsoft.UI.Xaml.Automation.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml::Automation;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::InitializeAutomationSurface()
{
    if (auto const settingsItem = ShellNavigationView().SettingsItem().try_as<NavigationViewItemBase>())
    {
        AutomationProperties::SetAutomationId(settingsItem, L"SettingsNavItem");
        AutomationProperties::SetName(settingsItem, L"SettingsNavItem");
    }
}

void ShellView::ApplySectionSelection(::Stereo2Spatial::ShellViewSection const section)
{
    ::Stereo2Spatial::ExecuteSectionSelectionInteraction(
        m_currentSection,
        m_configurationDomainState.loadFullModelInventoryInSettings,
        BuildSectionInteractionContext(),
        section);
}
} // namespace winrt::Stereo2Spatial::implementation
