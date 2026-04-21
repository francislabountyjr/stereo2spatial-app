#include "pch.h"
#include "Shell/Theme/ShellThemeSettingsCardView.xaml.h"
#if __has_include("ShellThemeSettingsCardView.g.cpp")
#include "ShellThemeSettingsCardView.g.cpp"
#endif

#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"
#include "Shell/Theme/ShellThemeSettingsCardHost.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml::Controls;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellThemeSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellThemeSettingsCardView::ShellThemeSettingsCardView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellThemeSettingsCardHost ShellThemeSettingsCardView::Host() const
{
    return m_host.get();
}

void ShellThemeSettingsCardView::Host(winrt::Stereo2Spatial::ShellThemeSettingsCardHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

void ShellThemeSettingsCardView::OnThemePresetSelectionChanged(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnThemePresetSelectionChanged,
        sender,
        args);
}

void ShellThemeSettingsCardView::OnThemePresetComboBoxDropDownClosed(
    winrt::Windows::Foundation::IInspectable const& sender,
    winrt::Windows::Foundation::IInspectable const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnThemePresetComboBoxDropDownClosed,
        sender,
        args);
}

void ShellThemeSettingsCardView::OnResetCustomThemeClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnResetCustomThemeClick,
        sender,
        args);
}

void ShellThemeSettingsCardView::OnThemeColorPickerColorChanged(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::Controls::ColorChangedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnThemeColorPickerColorChanged,
        sender,
        args);
}

event_token ShellThemeSettingsCardView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellThemeSettingsCardView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::ComboBox ShellThemeSettingsCardView::ThemePresetComboBoxElement()
{
    return ThemePresetComboBox();
}

Microsoft::UI::Xaml::Controls::TextBlock ShellThemeSettingsCardView::ThemeTextStrongSampleTextBlockElement()
{
    return ThemeTextStrongSampleTextBlock();
}

Microsoft::UI::Xaml::Controls::TextBlock ShellThemeSettingsCardView::ThemeTextMutedSampleTextBlockElement()
{
    return ThemeTextMutedSampleTextBlock();
}

void ShellThemeSettingsCardView::RaisePropertyChanged(std::wstring_view propertyName)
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
