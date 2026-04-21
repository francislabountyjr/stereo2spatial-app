#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>

#include "Shell/Playback/PlaybackReadAccess.h"
#include "Shell/Playback/PlaybackPanePresenter.h"
#include "ShellPlaybackBarHost.g.h"

namespace Stereo2Spatial
{
class ShellPlaybackCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellPlaybackBarHost : ShellPlaybackBarHostT<ShellPlaybackBarHost>
{
    ShellPlaybackBarHost() = default;
    ~ShellPlaybackBarHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommands> const& playbackCommands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring PlaybackSessionSummary() const;
    winrt::hstring PlaybackStatusSummary() const;
    bool CanPlayPreviousTrack() const;
    bool CanPausePlayback() const;
    bool CanResumePlayback() const;
    bool CanStopPlayback() const;
    bool CanPlayNextTrack() const;
    bool CanSwapPlaybackComparisonRoute() const;
    bool CanSeekPlayback() const;
    double PlaybackSeekPositionSeconds() const;
    double PlaybackSeekMaximumSeconds() const;
    winrt::hstring PlaybackTransportSummary() const;
    winrt::hstring PlaybackRouteSummary() const;
    bool IsComparisonPlaybackControlsVisible() const;
    double ComparisonLeftVolumePercent() const;
    winrt::hstring ComparisonLeftVolumeSummary() const;
    double ComparisonRightVolumePercent() const;
    winrt::hstring ComparisonRightVolumeSummary() const;
    double PlaybackVolumePercent() const;
    winrt::hstring PlaybackVolumeSummary() const;

    void OnPreviousTrackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPausePlaybackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnResumePlaybackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnStopPlaybackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnNextTrackClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnSwapComparisonSidesClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnPlaybackSeekValueChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
    void OnComparisonLeftVolumeValueChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
    void OnComparisonRightVolumeValueChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
    void OnPlaybackVolumeValueChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 20> kPlaybackPropertyNames{
        L"PlaybackSessionSummary",
        L"PlaybackStatusSummary",
        L"CanPlayPreviousTrack",
        L"CanPausePlayback",
        L"CanResumePlayback",
        L"CanStopPlayback",
        L"CanPlayNextTrack",
        L"CanSwapPlaybackComparisonRoute",
        L"CanSeekPlayback",
        L"PlaybackSeekPositionSeconds",
        L"PlaybackSeekMaximumSeconds",
        L"PlaybackTransportSummary",
        L"PlaybackRouteSummary",
        L"IsComparisonPlaybackControlsVisible",
        L"ComparisonLeftVolumePercent",
        L"ComparisonLeftVolumeSummary",
        L"ComparisonRightVolumePercent",
        L"ComparisonRightVolumeSummary",
        L"PlaybackVolumePercent",
        L"PlaybackVolumeSummary",
    };

    bool ReadPlaybackFlag(bool(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const;
    double ReadPlaybackValue(double(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const;
    winrt::hstring ReadPlaybackText(std::wstring(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const;
    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellPlaybackCommands> m_playbackCommands;
    std::weak_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_playbackReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellPlaybackBarHost : ShellPlaybackBarHostT<ShellPlaybackBarHost, implementation::ShellPlaybackBarHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
