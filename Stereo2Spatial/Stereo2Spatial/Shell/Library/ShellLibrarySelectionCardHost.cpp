#include "pch.h"

#include "Shell/Library/ShellLibrarySelectionCardHost.h"
#include "ShellLibrarySelectionCardHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibrarySelectionCardHost::~ShellLibrarySelectionCardHost()
{
    DetachPropertyChangeNotifier();
}

void ShellLibrarySelectionCardHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> const& playbackReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentPlaybackReadAccess = m_playbackReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentPlaybackReadAccess == playbackReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_playbackReadAccess = playbackReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kSelectionCardPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kSelectionCardPropertyNames);
}

hstring ShellLibrarySelectionCardHost::SelectedLibraryTrackTitle() const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->selectedLibraryTrackTitle};
        }
    }

    return {};
}

hstring ShellLibrarySelectionCardHost::SelectedLibraryTrackSummary() const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->selectedLibraryTrackSummary};
        }
    }

    return {};
}

hstring ShellLibrarySelectionCardHost::SelectedLibraryTrackTechnicalSummary() const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->selectedLibraryTrackTechnicalSummary};
        }
    }

    return {};
}

hstring ShellLibrarySelectionCardHost::SelectedLibraryTrackPath() const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->selectedLibraryTrackPath};
        }
    }

    return {};
}

hstring ShellLibrarySelectionCardHost::SelectedLibraryTrackBadge() const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->selectedLibraryTrackBadge};
        }
    }

    return {};
}

event_token ShellLibrarySelectionCardHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellLibrarySelectionCardHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellLibrarySelectionCardHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
