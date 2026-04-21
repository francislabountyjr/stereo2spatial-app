#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include "Shell/Playback/PlaybackReadAccess.h"
#include "Shell/Infrastructure/ShellProgressReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "ShellChromeSurfaceHost.g.h"

namespace Stereo2Spatial
{
class ShellChromeCommands;
class ShellPlaybackCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellAboutSectionHost;
struct ShellActionSummaryHost;
struct ShellPlaybackBarHost;
struct ShellSectionPresentationHost;

struct ShellChromeSurfaceHost : ShellChromeSurfaceHostT<ShellChromeSurfaceHost>
{
    ShellChromeSurfaceHost() = default;
    ~ShellChromeSurfaceHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> const& progressReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellChromeCommands> const& chromeCommands,
        std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommands> const& playbackCommands,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Stereo2Spatial::ShellAboutSectionHost AboutSectionHost();
    winrt::Stereo2Spatial::ShellActionSummaryHost ActionSummaryHost();
    winrt::Stereo2Spatial::ShellPlaybackBarHost PlaybackBarHost();
    winrt::Stereo2Spatial::ShellSectionPresentationHost SectionPresentationHost();
    void OnNavigationSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args);
    void OnPaneToggleRequested(
        Microsoft::UI::Xaml::Controls::TitleBar const& sender,
        winrt::Windows::Foundation::IInspectable const& args);
    void OnImportLibraryRootClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRescanLibraryClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnRefreshClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnSearchQuerySubmitted(
        Microsoft::UI::Xaml::Controls::AutoSuggestBox const& sender,
        Microsoft::UI::Xaml::Controls::AutoSuggestBoxQuerySubmittedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 4> kChromeSurfacePropertyNames{
        L"AboutSectionHost",
        L"ActionSummaryHost",
        L"PlaybackBarHost",
        L"SectionPresentationHost",
    };

    void RaiseChromeSurfacePropertyChanges();
    void RaisePropertyChanged(std::wstring_view propertyName);

    std::weak_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_playbackReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellProgressReadAccess> m_progressReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellChromeCommands> m_chromeCommands;
    std::weak_ptr<::Stereo2Spatial::ShellPlaybackCommands> m_playbackCommands;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Stereo2Spatial::ShellAboutSectionHost m_aboutSectionHost{nullptr};
    winrt::Stereo2Spatial::ShellActionSummaryHost m_actionSummaryHost{nullptr};
    winrt::Stereo2Spatial::ShellPlaybackBarHost m_playbackBarHost{nullptr};
    winrt::Stereo2Spatial::ShellSectionPresentationHost m_sectionPresentationHost{nullptr};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellChromeSurfaceHost : ShellChromeSurfaceHostT<ShellChromeSurfaceHost, implementation::ShellChromeSurfaceHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
