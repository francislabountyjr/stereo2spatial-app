#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Playback/PlaybackReadAccess.h"
#include "ShellLibrarySelectionCardHost.g.h"

namespace Stereo2Spatial
{
class ShellPropertyChangeNotifier;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellLibrarySelectionCardHost : ShellLibrarySelectionCardHostT<ShellLibrarySelectionCardHost>
{
    ShellLibrarySelectionCardHost() = default;
    ~ShellLibrarySelectionCardHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring SelectedLibraryTrackTitle() const;
    winrt::hstring SelectedLibraryTrackSummary() const;
    winrt::hstring SelectedLibraryTrackTechnicalSummary() const;
    winrt::hstring SelectedLibraryTrackPath() const;
    winrt::hstring SelectedLibraryTrackBadge() const;

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 5> kSelectionCardPropertyNames{
        L"SelectedLibraryTrackTitle",
        L"SelectedLibraryTrackSummary",
        L"SelectedLibraryTrackTechnicalSummary",
        L"SelectedLibraryTrackPath",
        L"SelectedLibraryTrackBadge",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_playbackReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellLibrarySelectionCardHost : ShellLibrarySelectionCardHostT<ShellLibrarySelectionCardHost, implementation::ShellLibrarySelectionCardHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
