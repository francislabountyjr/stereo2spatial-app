#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Startup/ShellStartupCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellDeferredStartupCommandContext ShellView::BuildDeferredStartupCommandContext()
{
    return ::Stereo2Spatial::ShellDeferredStartupCommandContext{
        .stateRootPath = m_configurationDomainState.stateRootPath,
        .managedModelsPath = m_configurationDomainState.managedModelsPath,
        .hrtfAssetsPath = m_configurationDomainState.hrtfAssetsPath,
        .selectedHrtfPath = m_generationAssetsDomainState.selectedHrtfPath,
        .logStartupCheckpoint =
            [this](std::wstring_view const checkpoint, std::wstring_view const details)
        {
            LogStartupCheckpoint(checkpoint, details);
        },
        .persistSelectedHrtfPath =
            [this](std::wstring_view const selectedHrtfPath)
        {
            m_configurationDomainState.settingsStore.SaveText(
                L"selected_hrtf_path",
                std::wstring(selectedHrtfPath));
        },
        .applySelectedHrtfPath =
            [this](std::wstring selectedHrtfPath)
        {
            m_generationAssetsDomainState.selectedHrtfPath = std::move(selectedHrtfPath);
        },
        .raiseGenerationPropertyChanges =
            [this]()
        {
            RaiseGenerationPropertyChanges();
        },
        .raiseLibraryPropertyChanges =
            [this]()
        {
            RaiseLibraryPropertyChanges();
        },
        .refreshNativeModelResidencyState =
            [this]()
        {
            RefreshNativeModelResidencyState();
        },
        .queueRefresh =
            [this](hstring const& summary)
        {
            ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
                BuildRefreshInteractionContext(),
                summary);
        },
        .reportUnexpectedAsyncFailure =
            [this](
                std::exception_ptr const& error,
                std::wstring_view const diagnosticsEventName,
                std::wstring_view const diagnosticsMessage,
                std::wstring_view const userSummary)
        {
            HandleUnexpectedAsyncFailure(
                error,
                diagnosticsEventName,
                diagnosticsMessage,
                userSummary);
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
