#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "App/AppTheme.h"
#include "App/LaunchOverrides.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::InitializeShellStatePathsAndSettings()
{
    InitializeShellStateStorageAndReadAccess();
    InitializeShellCommandAdapters();
    AttachActivityCommandHandlers();
    AttachLibraryMaintenanceCommandHandlers();
    AttachChromeCommandHandlers();
    AttachSettingsCommandHandlers();
    AttachLibraryCommandHandlers();
    AttachThemeCommandHandlers();
    AttachShellSurfaceHostDependencies();
}

void ShellView::ApplyAutomationThemeOverrides()
{
    auto const launchOverrides = ::Stereo2Spatial::GetLaunchOverrides();
    auto applyAutomationThemeOverride =
        [this](std::wstring_view roleId, std::wstring_view hexValue)
    {
        if (hexValue.empty())
        {
            return;
        }

        auto const fallbackColor = ::Stereo2Spatial::ThemeColorForRole(
            m_configurationDomainState.themeCoordinator.ResolvedThemePalette(),
            roleId);
        auto const overrideColor = ::Stereo2Spatial::ThemeColorFromHex(
            hexValue,
            fallbackColor);
        ::Stereo2Spatial::ExecuteThemeColorInteraction(
            BuildThemeInteractionContext(),
            roleId,
            overrideColor);
    };
    applyAutomationThemeOverride(
        L"text_strong",
        launchOverrides.themeTextStrongHex);
    applyAutomationThemeOverride(
        L"text_muted",
        launchOverrides.themeTextMutedHex);
}
} // namespace winrt::Stereo2Spatial::implementation
