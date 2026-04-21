#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "App/AppTheme.h"
#include "Shell/Theme/ThemeResourceApplication.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::ApplyResolvedThemeResources()
{
    ::Stereo2Spatial::ApplyThemeResources(
        Application::Current().Resources(),
        m_configurationDomainState.themeCoordinator.ResolvedThemePalette());
}

bool ShellView::TryApplyResolvedThemeResources(std::wstring_view operation)
{
    return ::Stereo2Spatial::TryApplyThemeResourcesWithDiagnostics(
        BuildThemeResourceApplicationContext(),
        operation);
}
} // namespace winrt::Stereo2Spatial::implementation
