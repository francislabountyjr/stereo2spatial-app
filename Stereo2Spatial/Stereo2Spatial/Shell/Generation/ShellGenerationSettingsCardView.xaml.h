#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "ShellGenerationSettingsCardView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellGenerationSettingsCardHost;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellGenerationSettingsCardView : ShellGenerationSettingsCardViewT<ShellGenerationSettingsCardView>
{
    ShellGenerationSettingsCardView();

    winrt::Stereo2Spatial::ShellGenerationSettingsCardHost Host() const;
    void Host(winrt::Stereo2Spatial::ShellGenerationSettingsCardHost const& value);

    void OnSettingsModelComboBoxDropDownOpened(
        winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Windows::Foundation::IInspectable const& args);
    void OnDownloadModelFromHuggingFaceClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnImportModelClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnImportHrtfClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnCancelRecommendedModelDownloadClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnToggleSelectedModelResidencyClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::weak_ref<winrt::Stereo2Spatial::ShellGenerationSettingsCardHost> m_host;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellGenerationSettingsCardView : ShellGenerationSettingsCardViewT<ShellGenerationSettingsCardView, implementation::ShellGenerationSettingsCardView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
