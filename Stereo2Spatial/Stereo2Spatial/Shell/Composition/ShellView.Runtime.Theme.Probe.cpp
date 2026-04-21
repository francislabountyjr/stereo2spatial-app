#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Theme/ThemeVisualProbe.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::QueueThemeVisualProbe(std::wstring_view operation)
{
    auto const operationCopy = std::wstring(operation);
    DispatcherQueue().TryEnqueue([weak = get_weak(), operationCopy]()
                                 {
            if (auto self = weak.get())
            {
                auto const details = ::Stereo2Spatial::BuildThemeVisualProbeDetails(
                    ::Stereo2Spatial::BuildShellThemeVisualProbeSnapshot(
                        self->BuildThemeVisualProbeContext(operationCopy)));

                ::Stereo2Spatial::LogDiagnosticsInfo(
                    L"shell.theme.visual_probe",
                    L"Recorded theme sample foreground colors after a theme update.",
                    details);
            } });
}
} // namespace winrt::Stereo2Spatial::implementation
