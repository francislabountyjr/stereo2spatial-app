#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Snapshot/SnapshotRefreshRuntimeFactory.h"

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext ShellView::BuildSnapshotRefreshSchedulerContext()
{
    return ::Stereo2Spatial::BuildShellSnapshotRefreshSchedulerContext(
        BuildSnapshotRefreshRuntimeServices());
}

::Stereo2Spatial::ShellRefreshInteractionContext ShellView::BuildRefreshInteractionContext()
{
    return ::Stereo2Spatial::BuildShellRefreshInteractionContext(
        BuildSnapshotRefreshRuntimeServices());
}

::Stereo2Spatial::ShellSnapshotRefreshCommandContext ShellView::BuildSnapshotRefreshCommandContext()
{
    return ::Stereo2Spatial::BuildShellSnapshotRefreshCommandContext(
        BuildSnapshotRefreshRuntimeServices());
}
} // namespace winrt::Stereo2Spatial::implementation
