#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Library/ShellLibraryTracksPaneView.xaml.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::InitializeWindowHandle(HWND windowHandle)
{
    m_lifecycleState.windowHandle = windowHandle;
    InitializeSystemMediaTransportControls();
    if (m_configurationDomainState.startupCoordinator.TakeWindowHandleInitializationLog())
    {
        LogStartupCheckpoint(
            L"window_handle_initialized",
            L"transport_controls=" +
                std::wstring(
                    m_playbackDomainState.systemMediaTransportBridgeState.controls ? L"true" : L"false"));
    }
}

void ShellView::InitializeSystemMediaTransportControls()
{
    ::Stereo2Spatial::EnsureShellSystemMediaTransportBridgeInitialized(
        BuildSystemMediaTransportBridgeContext(),
        m_playbackDomainState.systemMediaTransportBridgeState);
    UpdateSystemMediaTransportControls();
}

void ShellView::UpdateSystemMediaTransportControls()
{
    ::Stereo2Spatial::UpdateShellSystemMediaTransportBridge(
        BuildSystemMediaTransportBridgeContext(),
        m_playbackDomainState.systemMediaTransportBridgeState);
}
} // namespace winrt::Stereo2Spatial::implementation
