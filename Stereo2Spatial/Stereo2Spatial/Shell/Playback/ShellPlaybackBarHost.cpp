#include "pch.h"

#include "Shell/Playback/ShellPlaybackBarHost.h"
#include "ShellPlaybackBarHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellPlaybackBarHost::~ShellPlaybackBarHost()
{
    DetachPropertyChangeNotifier();
}

void ShellPlaybackBarHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommands> const& playbackCommands) noexcept
{
    if (m_playbackCommands.lock() == playbackCommands)
    {
        return;
    }

    m_playbackCommands = playbackCommands;
}

void ShellPlaybackBarHost::AttachPresentationDependencies(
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
            kPlaybackPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kPlaybackPropertyNames);
}

event_token ShellPlaybackBarHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellPlaybackBarHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellPlaybackBarHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
