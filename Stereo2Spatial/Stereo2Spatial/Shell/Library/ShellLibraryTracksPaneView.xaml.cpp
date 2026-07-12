#include "pch.h"
#include "Shell/Library/ShellLibraryTracksPaneView.xaml.h"
#if __has_include("ShellLibraryTracksPaneView.g.cpp")
#include "ShellLibraryTracksPaneView.g.cpp"
#endif

#include "Shell/Library/ShellLibraryTracksPaneHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibraryTracksPaneView::ShellLibraryTracksPaneView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellLibraryTracksPaneHost ShellLibraryTracksPaneView::Host() const
{
    return m_host.get();
}

void ShellLibraryTracksPaneView::Host(winrt::Stereo2Spatial::ShellLibraryTracksPaneHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

void ShellLibraryTracksPaneView::OnPlayLibraryTrackSourceClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnPlayLibraryTrackSourceClick(sender, args);
    }
}

void ShellLibraryTracksPaneView::OnPlayLibraryTrackSpatialClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnPlayLibraryTrackSpatialClick(sender, args);
    }
}

void ShellLibraryTracksPaneView::OnPlayLibraryTrackBinauralClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnPlayLibraryTrackBinauralClick(sender, args);
    }
}

void ShellLibraryTracksPaneView::OnPlayLibraryTrackComparisonClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnPlayLibraryTrackComparisonClick(sender, args);
    }
}

void ShellLibraryTracksPaneView::OnQueueLibraryTrackClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnQueueLibraryTrackClick(sender, args);
    }
}

void ShellLibraryTracksPaneView::OnQueueLibraryTrackSettingsClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    if (auto const host = m_host.get())
    {
        host.OnQueueLibraryTrackSettingsClick(sender, args);
    }
}

event_token ShellLibraryTracksPaneView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellLibraryTracksPaneView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::ListView ShellLibraryTracksPaneView::LibraryTrackListViewElement()
{
    try
    {
        return LibraryTrackListView();
    }
    catch (winrt::hresult_error const&)
    {
        return nullptr;
    }
}

void ShellLibraryTracksPaneView::RaisePropertyChanged(std::wstring_view propertyName)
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
