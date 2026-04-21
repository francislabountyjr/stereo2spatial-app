#include "pch.h"
#include "Shell/Library/ShellLibrarySelectionCardView.xaml.h"
#if __has_include("ShellLibrarySelectionCardView.g.cpp")
#include "ShellLibrarySelectionCardView.g.cpp"
#endif

#include "Shell/Library/ShellLibrarySelectionCardHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibrarySelectionCardView::ShellLibrarySelectionCardView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellLibrarySelectionCardHost ShellLibrarySelectionCardView::Host() const
{
    return m_host.get();
}

void ShellLibrarySelectionCardView::Host(winrt::Stereo2Spatial::ShellLibrarySelectionCardHost const& value)
{
    if (m_host.get() == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

event_token ShellLibrarySelectionCardView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellLibrarySelectionCardView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellLibrarySelectionCardView::RaisePropertyChanged(std::wstring_view propertyName)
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
