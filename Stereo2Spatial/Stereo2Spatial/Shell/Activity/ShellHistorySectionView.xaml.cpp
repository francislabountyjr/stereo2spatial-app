#include "pch.h"
#include "Shell/Activity/ShellHistorySectionView.xaml.h"
#if __has_include("ShellHistorySectionView.g.cpp")
#include "ShellHistorySectionView.g.cpp"
#endif

#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"
#include "Shell/Activity/ShellHistorySectionHost.h"

using namespace winrt;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellHistorySectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellHistorySectionView::ShellHistorySectionView()
{
    InitializeComponent();
}

ShellHistorySectionView::~ShellHistorySectionView()
{
    if (auto const host = m_host.get())
    {
        host.PropertyChanged(m_hostPropertyChangedToken);
    }
}

winrt::Stereo2Spatial::ShellHistorySectionHost ShellHistorySectionView::Host() const
{
    return m_host.get();
}

void ShellHistorySectionView::Host(winrt::Stereo2Spatial::ShellHistorySectionHost const& value)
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

void ShellHistorySectionView::OnHistoryListViewLoaded(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnHistoryListViewLoaded,
        sender,
        args);
}

void ShellHistorySectionView::OnHistoryListViewUnloaded(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnHistoryListViewUnloaded,
        sender,
        args);
}

void ShellHistorySectionView::OnRemoveHistoryJobClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnRemoveHistoryJobClick,
        sender,
        args);
}

event_token ShellHistorySectionView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellHistorySectionView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

Microsoft::UI::Xaml::Controls::ListView ShellHistorySectionView::HistoryListViewElement()
{
    try
    {
        return HistoryListView();
    }
    catch (winrt::hresult_error const&)
    {
        return nullptr;
    }
}

void ShellHistorySectionView::RaisePropertyChanged(std::wstring_view propertyName)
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
