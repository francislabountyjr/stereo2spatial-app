#pragma once

#include "App/AppTheme.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Theme/ThemeWorkflow.h"

#include <string>

#include <winrt/Microsoft.UI.Xaml.h>

namespace Stereo2Spatial
{
struct ShellThemeVisualProbeContext
{
    std::wstring operation;
    std::wstring presetId;
    AppThemePalette palette;
    ShellViewSection section = ShellViewSection::Library;
    uint32_t visibleTrackCount = 0;
    uint32_t visibleQueueCount = 0;
    uint32_t visibleHistoryCount = 0;
    winrt::Microsoft::UI::Xaml::DependencyObject visualRoot{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject strongTextSample{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject mutedTextSample{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject themePresetSelector{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject startupTraceToggle{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject searchBox{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject titleBar{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject navigationView{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject commandBar{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject playbackSeekSlider{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject playbackVolumeSlider{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject libraryList{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject queueList{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject historyList{nullptr};
};

[[nodiscard]] ShellThemeVisualProbeSnapshot BuildShellThemeVisualProbeSnapshot(
    ShellThemeVisualProbeContext const& context);
} // namespace Stereo2Spatial
