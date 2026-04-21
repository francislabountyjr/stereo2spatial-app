#pragma once

#include <string_view>

#include "ShellAboutSectionView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellAboutSectionHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellAboutSectionView : ShellAboutSectionViewT<ShellAboutSectionView>
{
    ShellAboutSectionView();

    winrt::Stereo2Spatial::ShellAboutSectionHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellAboutSectionHost const& value);
    void OnCheckForUpdatesClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnOpenExternalLinkClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellAboutSectionHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellAboutSectionView : ShellAboutSectionViewT<ShellAboutSectionView, implementation::ShellAboutSectionView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
