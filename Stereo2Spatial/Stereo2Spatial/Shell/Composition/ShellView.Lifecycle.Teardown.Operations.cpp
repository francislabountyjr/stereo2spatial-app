#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Infrastructure/ShellRetainedAsyncActionUtilities.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::CancelRetainedShellOperations() noexcept
{
    ::Stereo2Spatial::CancelRetainedAsyncActionNoThrow(
        m_maintenanceOperationState.importLibraryRootOperation);
    ::Stereo2Spatial::CancelRetainedAsyncActionNoThrow(
        m_maintenanceOperationState.rescanLibraryOperation);
    ::Stereo2Spatial::CancelRetainedAsyncActionNoThrow(
        m_generationAssetsDomainState.recommendedModelDownloadOperation);
}
} // namespace winrt::Stereo2Spatial::implementation
