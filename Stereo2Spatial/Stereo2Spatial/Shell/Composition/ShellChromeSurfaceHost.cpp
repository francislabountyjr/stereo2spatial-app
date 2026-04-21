#include "pch.h"

#include "Shell/Composition/ShellChromeSurfaceHost.h"
#include "ShellChromeSurfaceHost.g.cpp"

#include "Shell/About/ShellAboutSectionHost.h"
#include "Shell/Navigation/ShellChromeCommands.h"
#include "Shell/Infrastructure/ShellOwnedHostUtilities.h"
#include "Shell/Activity/ShellActionSummaryHost.h"
#include "Shell/Playback/ShellPlaybackBarHost.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Composition/ShellSectionPresentationHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellChromeSurfaceHost::~ShellChromeSurfaceHost()
{
}

void ShellChromeSurfaceHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> const& progressReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellChromeCommands> const& chromeCommands,
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommands> const& playbackCommands,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentSectionReadAccess = m_sectionReadAccess.lock();
    auto const currentPlaybackReadAccess = m_playbackReadAccess.lock();
    auto const currentProgressReadAccess = m_progressReadAccess.lock();
    auto const currentChromeCommands = m_chromeCommands.lock();
    auto const currentPlaybackCommands = m_playbackCommands.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentSectionReadAccess == sectionReadAccess &&
        currentPlaybackReadAccess == playbackReadAccess &&
        currentProgressReadAccess == progressReadAccess &&
        currentChromeCommands == chromeCommands &&
        currentPlaybackCommands == playbackCommands &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_sectionReadAccess = sectionReadAccess;
    m_playbackReadAccess = playbackReadAccess;
    m_progressReadAccess = progressReadAccess;
    m_chromeCommands = chromeCommands;
    m_playbackCommands = playbackCommands;
    m_propertyChangeNotifier = propertyChangeNotifier;
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellActionSummaryHost,
        winrt::Stereo2Spatial::implementation::ShellActionSummaryHost>(
        m_actionSummaryHost,
        [progressReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(progressReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellPlaybackBarHost,
        winrt::Stereo2Spatial::implementation::ShellPlaybackBarHost>(
        m_playbackBarHost,
        [playbackReadAccess, playbackCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(playbackCommands);
            host.AttachPresentationDependencies(playbackReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellSectionPresentationHost,
        winrt::Stereo2Spatial::implementation::ShellSectionPresentationHost>(
        m_sectionPresentationHost,
        [sectionReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(sectionReadAccess, propertyChangeNotifier);
        });
    RaiseChromeSurfacePropertyChanges();
}

winrt::Stereo2Spatial::ShellAboutSectionHost ShellChromeSurfaceHost::AboutSectionHost()
{
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellAboutSectionHost,
        winrt::Stereo2Spatial::implementation::ShellAboutSectionHost>(
        m_aboutSectionHost,
        [](auto&) {});
}

winrt::Stereo2Spatial::ShellActionSummaryHost ShellChromeSurfaceHost::ActionSummaryHost()
{
    auto const progressReadAccess = m_progressReadAccess.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellActionSummaryHost,
        winrt::Stereo2Spatial::implementation::ShellActionSummaryHost>(
        m_actionSummaryHost,
        [progressReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(progressReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellPlaybackBarHost ShellChromeSurfaceHost::PlaybackBarHost()
{
    auto const playbackReadAccess = m_playbackReadAccess.lock();
    auto const playbackCommands = m_playbackCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellPlaybackBarHost,
        winrt::Stereo2Spatial::implementation::ShellPlaybackBarHost>(
        m_playbackBarHost,
        [playbackReadAccess, playbackCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(playbackCommands);
            host.AttachPresentationDependencies(playbackReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellSectionPresentationHost ShellChromeSurfaceHost::SectionPresentationHost()
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellSectionPresentationHost,
        winrt::Stereo2Spatial::implementation::ShellSectionPresentationHost>(
        m_sectionPresentationHost,
        [sectionReadAccess, propertyChangeNotifier](auto& host)
        {
            host.AttachDependencies(sectionReadAccess, propertyChangeNotifier);
        });
}

void ShellChromeSurfaceHost::OnNavigationSelectionChanged(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        if (args.IsSettingsSelected())
        {
            chromeCommands->SelectSection(::Stereo2Spatial::ShellViewSection::Settings);
            return;
        }

        auto const selectedItem = args.SelectedItemContainer();
        auto const tag = selectedItem ? unbox_value_or<hstring>(selectedItem.Tag(), L"library") : hstring{L"library"};

        if (tag == L"queue")
        {
            chromeCommands->SelectSection(::Stereo2Spatial::ShellViewSection::Queue);
        }
        else if (tag == L"history")
        {
            chromeCommands->SelectSection(::Stereo2Spatial::ShellViewSection::History);
        }
        else if (tag == L"about")
        {
            chromeCommands->SelectSection(::Stereo2Spatial::ShellViewSection::About);
        }
        else
        {
            chromeCommands->SelectSection(::Stereo2Spatial::ShellViewSection::Library);
        }
    }
}

void ShellChromeSurfaceHost::OnPaneToggleRequested(
    Microsoft::UI::Xaml::Controls::TitleBar const&,
    Windows::Foundation::IInspectable const&)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        chromeCommands->ToggleNavigationPane();
    }
}

void ShellChromeSurfaceHost::OnImportLibraryRootClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        chromeCommands->StartImportLibraryRoot();
    }
}

void ShellChromeSurfaceHost::OnRescanLibraryClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        chromeCommands->StartRescanLibrary();
    }
}

void ShellChromeSurfaceHost::OnRefreshClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        chromeCommands->QueueRefresh(L"Refreshing library...");
    }
}

void ShellChromeSurfaceHost::OnSearchQuerySubmitted(
    Microsoft::UI::Xaml::Controls::AutoSuggestBox const&,
    Microsoft::UI::Xaml::Controls::AutoSuggestBoxQuerySubmittedEventArgs const& args)
{
    if (auto const chromeCommands = m_chromeCommands.lock())
    {
        chromeCommands->SubmitSearchQuery(args.QueryText().c_str());
    }
}

event_token ShellChromeSurfaceHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellChromeSurfaceHost::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellChromeSurfaceHost::RaiseChromeSurfacePropertyChanges()
{
    for (auto const propertyName : kChromeSurfacePropertyNames)
    {
        RaisePropertyChanged(propertyName);
    }
}

void ShellChromeSurfaceHost::RaisePropertyChanged(std::wstring_view propertyName)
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
