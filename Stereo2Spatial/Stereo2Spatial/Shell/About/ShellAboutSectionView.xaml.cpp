#include "pch.h"
#include "Shell/About/ShellAboutSectionView.xaml.h"
#if __has_include("ShellAboutSectionView.g.cpp")
#include "ShellAboutSectionView.g.cpp"
#endif

#include "Shell/About/ShellAboutSectionHost.h"
#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"

using namespace winrt;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellAboutSectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellAboutSectionView::ShellAboutSectionView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellAboutSectionHost ShellAboutSectionView::Host() const
{
    return m_host.get();
}

void ShellAboutSectionView::Host(winrt::Stereo2Spatial::ShellAboutSectionHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

void ShellAboutSectionView::OnOpenExternalLinkClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnOpenExternalLinkClick,
        sender,
        args);
}

void ShellAboutSectionView::OnCheckForUpdatesClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnCheckForUpdatesClick,
        sender,
        args);
}

event_token ShellAboutSectionView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellAboutSectionView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellAboutSectionView::RaisePropertyChanged(std::wstring_view propertyName)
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
