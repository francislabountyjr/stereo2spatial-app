#include "pch.h"
#include "Shell/Generation/ShellGenerationSettingsCardView.xaml.h"
#if __has_include("ShellGenerationSettingsCardView.g.cpp")
#include "ShellGenerationSettingsCardView.g.cpp"
#endif

#include "Shell/Infrastructure/ShellHostForwardingUtilities.h"
#include "Shell/Generation/ShellGenerationSettingsCardHost.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml::Controls;

namespace
{
using HostImplementation = winrt::Stereo2Spatial::implementation::ShellGenerationSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
ShellGenerationSettingsCardView::ShellGenerationSettingsCardView()
{
    InitializeComponent();
}

winrt::Stereo2Spatial::ShellGenerationSettingsCardHost ShellGenerationSettingsCardView::Host() const
{
    return m_host.get();
}

void ShellGenerationSettingsCardView::Host(
    winrt::Stereo2Spatial::ShellGenerationSettingsCardHost const& value)
{
    auto const currentHost = m_host.get();
    if (currentHost == value)
    {
        return;
    }

    m_host = value;
    RaisePropertyChanged(L"Host");
}

void ShellGenerationSettingsCardView::OnSettingsModelComboBoxDropDownOpened(
    winrt::Windows::Foundation::IInspectable const& sender,
    winrt::Windows::Foundation::IInspectable const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnSettingsModelComboBoxDropDownOpened,
        sender,
        args);
}

void ShellGenerationSettingsCardView::OnDownloadModelFromHuggingFaceClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnDownloadModelFromHuggingFaceClick,
        sender,
        args);
}

void ShellGenerationSettingsCardView::OnImportModelClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnImportModelClick,
        sender,
        args);
}

void ShellGenerationSettingsCardView::OnImportHrtfClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnImportHrtfClick,
        sender,
        args);
}

void ShellGenerationSettingsCardView::OnCancelRecommendedModelDownloadClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnCancelRecommendedModelDownloadClick,
        sender,
        args);
}

void ShellGenerationSettingsCardView::OnToggleSelectedModelResidencyClick(
    winrt::Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const& args)
{
    ::Stereo2Spatial::ForwardToShellHost<HostImplementation>(
        m_host.get(),
        &HostImplementation::OnToggleSelectedModelResidencyClick,
        sender,
        args);
}

event_token ShellGenerationSettingsCardView::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellGenerationSettingsCardView::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellGenerationSettingsCardView::RaisePropertyChanged(std::wstring_view propertyName)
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
