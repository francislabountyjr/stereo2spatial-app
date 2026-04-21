#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "App/AppTheme.h"
#include "App/LaunchOverrides.h"
#include "Shell/Infrastructure/ShellProgressReadAccess.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Stereo2Spatial::implementation
{
ShellView::ShellView() : m_currentSection(::Stereo2Spatial::ShellViewSection::Library)
{
    ::Stereo2Spatial::EnsureThemeResources(Application::Current().Resources());
    m_lifecycleState.disableQueueWorkerForAutomation =
        ::Stereo2Spatial::GetLaunchOverrides().disableQueueWorker;
    m_lifecycleState.simulatePlaybackForAutomation =
        ::Stereo2Spatial::GetLaunchOverrides().simulatePlayback;
    m_lifecycleState.simulateGenerationForAutomation =
        ::Stereo2Spatial::GetLaunchOverrides().simulateGeneration;
    m_configurationDomainState.settingsStore = ::Stereo2Spatial::ShellSettingsStore{
        ::Stereo2Spatial::ShellSettingsStore::NormalizeNamespacePrefix(
            ::Stereo2Spatial::GetLaunchOverrides().settingsNamespace)};
    if (!m_shellPropertyChangeNotifier)
    {
        m_shellPropertyChangeNotifier =
            std::make_shared<::Stereo2Spatial::ShellPropertyChangeNotifier>();
    }
    ::Stereo2Spatial::ExecuteLoadPersistedThemeInteraction(
        BuildThemeInteractionContext());
    InitializeComponent();
    InitializeAutomationSurface();
    InitializeShellStatePathsAndSettings();
    ApplyAutomationThemeOverrides();
    InitializeShellTimers();

    ShellNavigationView().SelectedItem(LibraryNavItem());
    ApplySectionSelection(::Stereo2Spatial::ShellViewSection::Library);
    RefreshPlaybackPanePresentationState();
    RegisterDeferredStartupLoadedHandler();
    LogShellInitialization();
}
} // namespace winrt::Stereo2Spatial::implementation
