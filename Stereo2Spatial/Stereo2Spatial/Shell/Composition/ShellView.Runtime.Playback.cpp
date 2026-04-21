#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellPlaybackRuntime ShellView::PlaybackRuntime()
{
    return ::Stereo2Spatial::BuildShellPlaybackRuntime(
        m_configurationDomainState.stateRootPath,
        BuildPlaybackRuntimeServices());
}
} // namespace winrt::Stereo2Spatial::implementation
