#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Generation/GenerationAssetRuntimeFactory.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellGenerationAssetRuntimeServices ShellView::BuildGenerationAssetRuntimeServices()
{
    auto const weak = get_weak();
    ::Stereo2Spatial::ShellGenerationAssetRuntimeServices services{
        .dispatcher = DispatcherQueue(),
        .managedModelsPath = m_configurationDomainState.managedModelsPath,
        .hrtfAssetsPath = m_configurationDomainState.hrtfAssetsPath,
        .selectedModelPath = &m_generationAssetsDomainState.selectedModelPath,
        .selectedHrtfPath = &m_generationAssetsDomainState.selectedHrtfPath,
        .loadedRuntimeModelPath = &m_generationAssetsDomainState.loadedRuntimeModelPath,
        .recommendedModelDownloadSummary = &m_generationAssetsDomainState.operationState.recommendedModelDownloadSummary,
        .maintenanceOperationState = &m_maintenanceOperationState,
        .generationAssetOperationState = &m_generationAssetsDomainState.operationState,
        .libraryQueueOperationState = &m_catalogDomainState.libraryQueueOperationState,
        .pickFolderPathAsync =
            [this](::Stereo2Spatial::ShellFolderPickerPurpose const purpose)
        {
            return PickFolderPathAsync(purpose);
        },
        .selectedModelDetails =
            [this]()
        {
            return ::Stereo2Spatial::BuildShellSelectedModelDetails(
                m_generationAssetsDomainState.selectedModel);
        },
        .preferGpuEnabled =
            [this]()
        {
            return m_configurationDomainState.settingsCoordinator.PreferGpuEnabled();
        },
        .ensureModelInventoryLoaded =
            [this]()
        {
            m_configurationDomainState.loadFullModelInventoryInSettings = true;
        },
        .saveString =
            [this](std::wstring_view const key, std::wstring_view const value)
        {
            m_configurationDomainState.settingsStore.SaveText(
                key,
                std::wstring(value));
        },
        .updateActionSummary =
            [weak](hstring const& summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(summary);
            }
        },
        .raiseGenerationPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaiseGenerationPropertyChanges();
            }
        },
        .raiseLibraryPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaiseLibraryPropertyChanges();
            }
        },
        .raisePropertyChanged =
            [weak](std::wstring_view const propertyName)
        {
            if (auto self = weak.get())
            {
                self->RaisePropertyChanged(propertyName);
            }
        },
        .refreshNativeModelResidencyState =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RefreshNativeModelResidencyState();
            }
        },
        .queueRefresh =
            [weak](hstring const& summary)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
                    self->BuildRefreshInteractionContext(),
                    summary);
            }
        },
        .reportUnexpectedAsyncFailure =
            [weak](
                std::exception_ptr const& error,
                std::wstring_view const diagnosticsEventName,
                std::wstring_view const diagnosticsMessage,
                std::wstring_view const userSummary)
        {
            if (auto self = weak.get())
            {
                self->HandleUnexpectedAsyncFailure(
                    error,
                    diagnosticsEventName,
                    diagnosticsMessage,
                    userSummary);
            }
        },
    };
    return services;
}
} // namespace winrt::Stereo2Spatial::implementation
