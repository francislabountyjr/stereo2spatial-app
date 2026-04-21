#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Theme/ThemeVisualProbeAdapter.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellThemeVisualProbeContext ShellView::BuildThemeVisualProbeContext(
    std::wstring_view operation)
{
    if (!m_shellThemeVisualProbeAdapter)
    {
        return {
            .operation = std::wstring(operation),
            .visualRoot = *this,
        };
    }

    return m_shellThemeVisualProbeAdapter->BuildContext(
        operation,
        ::Stereo2Spatial::ShellThemeVisualProbeSources{
            .visualRoot = *this,
            .searchBox = ShellSearchBox(),
            .titleBar = AppTitleBar(),
            .navigationView = ShellNavigationView(),
            .commandBar = ShellSectionCommandBar(),
            .themeSettingsCardRoot = ThemeSettingsCardRoot(),
            .playbackBarRoot = ShellPlaybackBarRoot(),
            .historySectionRoot = HistorySectionRoot(),
            .queueSectionRoot = QueueSectionRoot(),
            .libraryTracksPaneRoot = LibraryTracksPaneRoot(),
            .diagnosticsSettingsCardRoot = DiagnosticsSettingsCardRoot(),
        });
}
} // namespace winrt::Stereo2Spatial::implementation
