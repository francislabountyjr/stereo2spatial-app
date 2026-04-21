#include "pch.h"
#include "Shell/Library/ShellLibraryRootsPaneView.xaml.h"
#if __has_include("ShellLibraryRootsPaneView.g.cpp")
#include "ShellLibraryRootsPaneView.g.cpp"
#endif

#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"
#include "Shell/Library/ShellLibraryRootsPaneHost.h"

using namespace winrt;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellLibraryRootsPaneHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellLibraryRootsPaneView::ShellLibraryRootsPaneView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellLibraryRootsPaneHost ShellLibraryRootsPaneView::Host() const
{
    return m_host.get();
}

void ShellLibraryRootsPaneView::Host(winrt::Stereo2Spatial::ShellLibraryRootsPaneHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

void ShellLibraryRootsPaneView::OnRemoveLibraryRootClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnRemoveLibraryRootClick,
        sender,
        args);
}

event_token ShellLibraryRootsPaneView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellLibraryRootsPaneView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellLibraryRootsPaneView::RaisePropertyChanged(std::wstring_view propertyName)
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
