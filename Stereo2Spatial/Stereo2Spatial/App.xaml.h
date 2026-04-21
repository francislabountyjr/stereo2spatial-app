#pragma once

#include "App.xaml.g.h"
#include "App/AppLifecycleWorkflow.h"
#include "App/State/StateRootIsolation.h"

namespace winrt::Stereo2Spatial::implementation
{
struct App : AppT<App>
{
    App();
    ~App();

    void OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&);

  private:
    [[nodiscard]] ::Stereo2Spatial::AppDesktopNotificationWorkflowContext BuildDesktopNotificationWorkflowContext();
    [[nodiscard]] ::Stereo2Spatial::AppLifecycleShutdownContext BuildLifecycleShutdownContext();
    void RegisterDesktopNotificationInvokedHandler();
    void UnregisterDesktopNotificationInvokedHandler() noexcept;
    void HandleDesktopNotificationInvoked();
    void RegisterPrimaryInstanceActivationHandler();
    void UnregisterPrimaryInstanceActivationHandler() noexcept;
    void ActivateMainWindow();

    winrt::Microsoft::UI::Xaml::Window window{nullptr};
    winrt::Microsoft::Windows::AppLifecycle::AppInstance m_primaryInstance{nullptr};
    ::Stereo2Spatial::StateRootLease m_stateRootLease;
    winrt::event_token m_desktopNotificationInvokedToken{};
    winrt::event_token m_primaryInstanceActivatedToken{};
    ::Stereo2Spatial::AppLifecycleInteractionState m_lifecycleInteractionState;
    bool m_pendingWindowActivation = false;
    bool m_skipLifecycleShutdown = false;
};
} // namespace winrt::Stereo2Spatial::implementation
