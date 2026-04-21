#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::UnregisterDeferredStartupLoadedHandler() noexcept
{
    if (!m_lifecycleState.interactionState.deferredStartupLoadedHandlerRegistered)
    {
        return;
    }

    try
    {
        Loaded(m_lifecycleState.loadedToken);
    }
    catch (...)
    {
    }

    m_lifecycleState.loadedToken = {};
}

void ShellView::StopAndReleaseTimer(
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer& timer) noexcept
{
    if (!timer)
    {
        return;
    }

    try
    {
        timer.Stop();
    }
    catch (...)
    {
    }

    timer = nullptr;
}
} // namespace winrt::Stereo2Spatial::implementation
