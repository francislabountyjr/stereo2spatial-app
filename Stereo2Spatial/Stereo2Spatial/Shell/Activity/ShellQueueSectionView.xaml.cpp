#include "pch.h"
#include "Shell/Activity/ShellQueueSectionView.xaml.h"
#if __has_include("ShellQueueSectionView.g.cpp")
#include "ShellQueueSectionView.g.cpp"
#endif

#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"
#include "Shell/Activity/ShellQueueSectionHost.h"

using namespace winrt;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellQueueSectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellQueueSectionView::ShellQueueSectionView()
{
    InitializeComponent();
}

ShellQueueSectionView::~ShellQueueSectionView()
{
    if (auto const host = m_host.get())
    {
        host.PropertyChanged(m_hostPropertyChangedToken);
    }
}

winrt::Stereo2Spatial::ShellQueueSectionHost ShellQueueSectionView::Host() const
{
    return m_host.get();
}

void ShellQueueSectionView::Host(winrt::Stereo2Spatial::ShellQueueSectionHost const& value)
{
    auto const currentHost = m_host.get();
    if (currentHost == value)
    {
        return;
    }

    if (currentHost)
    {
        currentHost.PropertyChanged(m_hostPropertyChangedToken);
        m_hostPropertyChangedToken = {};
    }

    m_host = value;
    if (auto const nextHost = m_host.get())
    {
        auto const weak = get_weak();
        m_hostPropertyChangedToken = nextHost.PropertyChanged(
            [weak](
                Windows::Foundation::IInspectable const&,
                Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const&)
            {
                if (auto self = weak.get())
                {
                    self->RaisePropertyChanged(L"Host");
                }
            });
    }

    RaisePropertyChanged(L"Host");
}

void ShellQueueSectionView::OnLibraryQueueListViewLoaded(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnLibraryQueueListViewLoaded,
        sender,
        args);
}

void ShellQueueSectionView::OnPrioritizeQueueJobClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnPrioritizeQueueJobClick,
        sender,
        args);
}

void ShellQueueSectionView::OnCancelQueueJobClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnCancelQueueJobClick,
        sender,
        args);
}

void ShellQueueSectionView::OnRetryQueueJobClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnRetryQueueJobClick,
        sender,
        args);
}

void ShellQueueSectionView::OnRemoveQueueJobClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnRemoveQueueJobClick,
        sender,
        args);
}

event_token ShellQueueSectionView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellQueueSectionView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::ListView ShellQueueSectionView::LibraryQueueListViewElement()
{
    try
    {
        return LibraryQueueListView();
    }
    catch (winrt::hresult_error const&)
    {
        return nullptr;
    }
}

void ShellQueueSectionView::RaisePropertyChanged(std::wstring_view propertyName)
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
