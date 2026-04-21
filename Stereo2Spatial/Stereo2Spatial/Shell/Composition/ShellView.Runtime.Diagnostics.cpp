#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::LogStartupCheckpoint(std::wstring_view checkpoint, std::wstring_view details) const
{
    if (!::Stereo2Spatial::DiagnosticsStartupTracingEnabled())
    {
        return;
    }

    auto checkpointDetails = std::wstring(L"checkpoint=");
    checkpointDetails.append(checkpoint);
    checkpointDetails.append(L"; ");
    checkpointDetails.append(m_configurationDomainState.startupCoordinator.BuildCheckpointDetails(details));

    auto message = std::wstring(L"Startup checkpoint: ");
    message.append(checkpoint);
    message.push_back(L'.');
    ::Stereo2Spatial::LogDiagnosticsInfo(
        L"shell.startup_checkpoint",
        message,
        checkpointDetails);
}
} // namespace winrt::Stereo2Spatial::implementation
