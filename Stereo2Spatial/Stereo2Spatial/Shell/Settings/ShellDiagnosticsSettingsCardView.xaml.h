#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellDiagnosticsSettingsCardView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellDiagnosticsSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellDiagnosticsSettingsCardView : ShellDiagnosticsSettingsCardViewT<ShellDiagnosticsSettingsCardView>
{
    ShellDiagnosticsSettingsCardView();

    winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost const& value);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

    Microsoft::UI::Xaml::Controls::ToggleSwitch CollectStartupTracesToggleElement();

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellDiagnosticsSettingsCardView : ShellDiagnosticsSettingsCardViewT<ShellDiagnosticsSettingsCardView, implementation::ShellDiagnosticsSettingsCardView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
