#pragma once

#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Windows.Foundation.h>

#include "Shell/Theme/ThemeVisualProbe.h"

namespace Stereo2Spatial
{
struct ShellCatalogReadAccess;
struct ShellConfigurationReadAccess;
struct ShellSectionReadAccess;

struct ShellThemeVisualProbeSources final
{
    winrt::Microsoft::UI::Xaml::DependencyObject visualRoot{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject searchBox{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject titleBar{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject navigationView{nullptr};
    winrt::Microsoft::UI::Xaml::DependencyObject commandBar{nullptr};
    winrt::Windows::Foundation::IInspectable themeSettingsCardRoot{nullptr};
    winrt::Windows::Foundation::IInspectable playbackBarRoot{nullptr};
    winrt::Windows::Foundation::IInspectable historySectionRoot{nullptr};
    winrt::Windows::Foundation::IInspectable queueSectionRoot{nullptr};
    winrt::Windows::Foundation::IInspectable libraryTracksPaneRoot{nullptr};
    winrt::Windows::Foundation::IInspectable diagnosticsSettingsCardRoot{nullptr};
};

class ShellThemeVisualProbeAdapter final
{
  public:
    void AttachDependencies(
        std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess,
        std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept;

    [[nodiscard]] ShellThemeVisualProbeContext BuildContext(
        std::wstring_view operation,
        ShellThemeVisualProbeSources const& sources) const;

  private:
    std::weak_ptr<ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<ShellCatalogReadAccess> m_catalogReadAccess;
};
} // namespace Stereo2Spatial
