#include "pch.h"

#include "Shell/Theme/ShellThemeSettingsCardHost.h"
#include "ShellThemeSettingsCardHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellThemeSettingsCardHost::~ShellThemeSettingsCardHost()
{
    DetachPropertyChangeNotifier();
}

void ShellThemeSettingsCardHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellThemeCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellThemeSettingsCardHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentConfigurationReadAccess == configurationReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_configurationReadAccess = configurationReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kThemePropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kThemePropertyNames);
}

event_token ShellThemeSettingsCardHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellThemeSettingsCardHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellThemeSettingsCardHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
