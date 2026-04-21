#include "pch.h"

#include "Shell/Activity/ShellActionSummaryHost.h"
#include "ShellActionSummaryHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellActionSummaryHost::~ShellActionSummaryHost()
{
    DetachPropertyChangeNotifier();
}

void ShellActionSummaryHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> const& progressReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentProgressReadAccess = m_progressReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentProgressReadAccess == progressReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    DetachPropertyChangeNotifier();
    m_progressReadAccess = progressReadAccess;
    m_propertyChangeNotifier = propertyChangeNotifier;
    if (propertyChangeNotifier)
    {
        m_propertyChangeToken = propertyChangeNotifier->PropertyChanged(
            [this](
                IInspectable const&,
                Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args)
            {
                ::Stereo2Spatial::HandleShellBindablePropertySourceChanged(
                    *this,
                    m_propertyChanged,
                    args,
                    kActionSummaryPropertyNames);
            });
    }

    ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
        *this,
        m_propertyChanged,
        kActionSummaryPropertyNames);
}

hstring ShellActionSummaryHost::LastActionSummary() const
{
    if (auto const progressReadAccess = m_progressReadAccess.lock();
        progressReadAccess)
    {
        if (auto const progressState = progressReadAccess->ProgressInteractionState())
        {
            return ::Stereo2Spatial::CurrentActionSummary(progressState);
        }
    }

    return {};
}

bool ShellActionSummaryHost::HasActionSummary() const
{
    if (auto const progressReadAccess = m_progressReadAccess.lock();
        progressReadAccess)
    {
        if (auto const progressState = progressReadAccess->ProgressInteractionState())
        {
            return ::Stereo2Spatial::HasActionSummary(progressState);
        }
    }

    return false;
}

event_token ShellActionSummaryHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellActionSummaryHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellActionSummaryHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
