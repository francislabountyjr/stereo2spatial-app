#include "pch.h"
#include "Shell/Settings/ShellBehaviorSettingsCardView.xaml.h"
#if __has_include("ShellBehaviorSettingsCardView.g.cpp")
#include "ShellBehaviorSettingsCardView.g.cpp"
#endif

#include "Shell/Settings/ShellBehaviorSettingsCardHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellBehaviorSettingsCardView::ShellBehaviorSettingsCardView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost ShellBehaviorSettingsCardView::Host() const
{
    return m_host.get();
}

void ShellBehaviorSettingsCardView::Host(winrt::Stereo2Spatial::ShellBehaviorSettingsCardHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

event_token ShellBehaviorSettingsCardView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellBehaviorSettingsCardView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellBehaviorSettingsCardView::RaisePropertyChanged(std::wstring_view propertyName)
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
