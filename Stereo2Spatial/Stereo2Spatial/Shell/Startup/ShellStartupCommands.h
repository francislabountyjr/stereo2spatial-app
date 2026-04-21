#pragma once

#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"
#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Startup/ShellStartupCoordinator.h"

#include <exception>
#include <functional>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellDeferredStartupScheduleContext
{
    ShellStartupCoordinator& startupCoordinator;
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::function<void(std::wstring_view checkpoint, std::wstring_view details)> logStartupCheckpoint;
    std::function<void()> executeDeferredStartupAsync;
};

struct ShellStartupQueuePumpContext
{
    ShellStartupCoordinator& startupCoordinator;
    std::function<void()> pumpLibraryGenerationQueueAsync;
};

struct ShellDeferredStartupCommandContext
{
    std::wstring stateRootPath;
    std::wstring managedModelsPath;
    std::wstring hrtfAssetsPath;
    std::wstring selectedHrtfPath;
    std::function<void(std::wstring_view checkpoint, std::wstring_view details)> logStartupCheckpoint;
    std::function<InterruptedGenerationRecoverySummary(std::wstring_view stateRootPath)>
        recoverInterruptedGenerationState;
    std::function<ShellDefaultHrtfSelectionResult(
        std::wstring_view currentSelectedHrtfPath,
        std::function<void(std::wstring_view)> const& persistSelection)>
        ensureDefaultHrtfSelection;
    std::function<void(std::wstring_view selectedHrtfPath)> persistSelectedHrtfPath;
    std::function<void(std::wstring selectedHrtfPath)> applySelectedHrtfPath;
    std::function<void()> raiseGenerationPropertyChanges;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> refreshNativeModelResidencyState;
    std::function<void(winrt::hstring const& summary)> queueRefresh;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

void ExecuteScheduleDeferredStartupCommand(
    ShellDeferredStartupScheduleContext const& context);
void ExecuteEnsureStartupQueuePumpCommand(
    ShellStartupQueuePumpContext const& context);
winrt::Windows::Foundation::IAsyncAction ExecuteDeferredStartupCommandAsync(
    ShellDeferredStartupCommandContext context);
} // namespace Stereo2Spatial
