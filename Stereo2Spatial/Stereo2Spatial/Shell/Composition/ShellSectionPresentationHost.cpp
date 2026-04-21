#include "pch.h"

#include "Shell/Composition/ShellSectionPresentationHost.h"
#include "ShellSectionPresentationHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellSectionPresentationHost::~ShellSectionPresentationHost()
{
    DetachPropertyChangeNotifier();
}

void ShellSectionPresentationHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentSectionReadAccess = m_sectionReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentSectionReadAccess == sectionReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    DetachPropertyChangeNotifier();
    m_sectionReadAccess = sectionReadAccess;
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
                    kSectionPresentationPropertyNames);
            });
    }

    ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
        *this,
        m_propertyChanged,
        kSectionPresentationPropertyNames);
}

hstring ShellSectionPresentationHost::CurrentSectionSubtitle() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return hstring{
                ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).subtitle};
        }
    }

    return {};
}

hstring ShellSectionPresentationHost::CurrentSectionHeading() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return hstring{
                ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).heading};
        }
    }

    return {};
}

bool ShellSectionPresentationHost::IsLibrarySectionVisible() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).libraryVisible;
        }
    }

    return false;
}

bool ShellSectionPresentationHost::IsQueueSectionVisible() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).queueVisible;
        }
    }

    return false;
}

bool ShellSectionPresentationHost::IsHistorySectionVisible() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).historyVisible;
        }
    }

    return false;
}

bool ShellSectionPresentationHost::IsAboutSectionVisible() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).aboutVisible;
        }
    }

    return false;
}

bool ShellSectionPresentationHost::IsSettingsSectionVisible() const
{
    if (auto const sectionReadAccess = m_sectionReadAccess.lock();
        sectionReadAccess)
    {
        if (auto const currentSection = sectionReadAccess->CurrentSection())
        {
            return ::Stereo2Spatial::BuildShellSectionPresentation(*currentSection).settingsVisible;
        }
    }

    return false;
}

event_token ShellSectionPresentationHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellSectionPresentationHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellSectionPresentationHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
