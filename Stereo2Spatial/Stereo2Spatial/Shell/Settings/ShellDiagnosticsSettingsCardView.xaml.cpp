#include "pch.h"
#include "Shell/Settings/ShellDiagnosticsSettingsCardView.xaml.h"
#if __has_include("ShellDiagnosticsSettingsCardView.g.cpp")
#include "ShellDiagnosticsSettingsCardView.g.cpp"
#endif

#include "Shell/Settings/ShellDiagnosticsSettingsCardHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellDiagnosticsSettingsCardView::ShellDiagnosticsSettingsCardView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost ShellDiagnosticsSettingsCardView::Host() const
{
    return m_host.get();
}

void ShellDiagnosticsSettingsCardView::Host(
    winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

event_token ShellDiagnosticsSettingsCardView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellDiagnosticsSettingsCardView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::ToggleSwitch ShellDiagnosticsSettingsCardView::CollectStartupTracesToggleElement()
{
    return CollectStartupTracesToggle();
}

void ShellDiagnosticsSettingsCardView::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(
        *this,
        Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
