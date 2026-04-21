#pragma once

#include <array>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Data.h>

#include "ShellAboutSectionHost.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct ShellAboutSectionHost : ShellAboutSectionHostT<ShellAboutSectionHost>
{
    ShellAboutSectionHost();

    winrt::hstring AppVersionSummary() const;
    winrt::hstring UpdateStatusSummary() const;
    bool CanCheckForUpdates() const noexcept;
    bool IsCheckingForUpdates() const noexcept;
    void OnCheckForUpdatesClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    void OnOpenExternalLinkClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 4> kAboutPropertyNames{
        L"AppVersionSummary",
        L"UpdateStatusSummary",
        L"CanCheckForUpdates",
        L"IsCheckingForUpdates",
    };
    static constexpr std::array<std::wstring_view, 3> kUpdateStatePropertyNames{
        L"UpdateStatusSummary",
        L"CanCheckForUpdates",
        L"IsCheckingForUpdates",
    };

    void FinishUpdateCheck(winrt::hstring const& statusSummary);
    winrt::fire_and_forget OpenExternalLinkAsync(std::wstring tag);
    winrt::fire_and_forget CheckForUpdatesAsync();

    winrt::hstring m_appVersionSummary;
    winrt::hstring m_updateStatusSummary;
    bool m_checkForUpdatesSupported = false;
    bool m_isCheckingForUpdates = false;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellAboutSectionHost : ShellAboutSectionHostT<ShellAboutSectionHost, implementation::ShellAboutSectionHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
