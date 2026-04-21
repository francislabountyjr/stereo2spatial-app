#include "pch.h"

#include "Shell/Settings/ShellBehaviorSettingsCardHost.h"
#include "ShellBehaviorSettingsCardHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellBehaviorSettingsCardHost::~ShellBehaviorSettingsCardHost()
{
    DetachPropertyChangeNotifier();
}

void ShellBehaviorSettingsCardHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellBehaviorSettingsCardHost::AttachPresentationDependencies(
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
            kBehaviorPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kBehaviorPropertyNames);
}

bool ShellBehaviorSettingsCardHost::RestoreLastSessionEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.RestoreLastSessionEnabled();
        }
    }

    return false;
}

void ShellBehaviorSettingsCardHost::RestoreLastSessionEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetRestoreLastSessionEnabled(value);
    }
}

bool ShellBehaviorSettingsCardHost::AutoDeleteSpatialArtifactEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.AutoDeleteSpatialArtifactEnabled();
        }
    }

    return false;
}

void ShellBehaviorSettingsCardHost::AutoDeleteSpatialArtifactEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetAutoDeleteSpatialArtifactEnabled(value);
    }
}

bool ShellBehaviorSettingsCardHost::AutoSkipBinauralArtifactEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.AutoSkipBinauralArtifactEnabled();
        }
    }

    return false;
}

void ShellBehaviorSettingsCardHost::AutoSkipBinauralArtifactEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetAutoSkipBinauralArtifactEnabled(value);
    }
}

bool ShellBehaviorSettingsCardHost::QueueCompletionNotificationsEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.QueueCompletionNotificationsEnabled();
        }
    }

    return false;
}

void ShellBehaviorSettingsCardHost::QueueCompletionNotificationsEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetQueueCompletionNotificationsEnabled(value);
    }
}

event_token ShellBehaviorSettingsCardHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellBehaviorSettingsCardHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellBehaviorSettingsCardHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
