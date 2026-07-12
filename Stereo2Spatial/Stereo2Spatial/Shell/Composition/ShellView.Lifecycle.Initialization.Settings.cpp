#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Generation/GenerationAssetCommands.h"
#include "Shell/Generation/GenerationAssetRuntimeFactory.h"
#include "Shell/Settings/SettingsCommands.h"
#include "Shell/Settings/SettingsInteractionHandlers.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Infrastructure/ShellRetainedAsyncActionUtilities.h"

#include <utility>

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::AttachSettingsCommandHandlers()
{
    auto const weak = get_weak();

    m_shellBehaviorSettingsCommands->AttachSettingsInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildSettingsInteractionContext();
            }

            return ::Stereo2Spatial::ShellSettingsInteractionContext{};
        });
    m_shellDiagnosticsCommands->AttachSettingsInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildSettingsInteractionContext();
            }

            return ::Stereo2Spatial::ShellSettingsInteractionContext{};
        });
    m_shellDiagnosticsCommands->AttachOpenDiagnosticsStateFolderHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                [self]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteOpenDiagnosticsStateFolderCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        self->m_configurationDomainState.stateRootPath);
                }();
            }
        });
    m_shellDiagnosticsCommands->AttachOpenDiagnosticsLogsFolderHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                [self]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteOpenDiagnosticsLogsFolderCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        self->m_configurationDomainState.logsPath);
                }();
            }
        });
    m_shellDiagnosticsCommands->AttachExportDiagnosticsPackageHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                [self]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteExportDiagnosticsPackageCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        ::Stereo2Spatial::BindShellMaintenanceOperationState(
                            self->m_maintenanceOperationState));
                }();
            }
        });

    m_shellGenerationSettingsCommands->AttachSectionReadAccess(m_shellSectionReadAccess);
    m_shellGenerationSettingsCommands->AttachCatalogReadAccess(m_shellCatalogReadAccess);
    m_shellGenerationSettingsCommands->AttachConfigurationReadAccess(m_shellConfigurationReadAccess);
    m_shellGenerationSettingsCommands->AttachSettingsInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildSettingsInteractionContext();
            }

            return ::Stereo2Spatial::ShellSettingsInteractionContext{};
        });
    m_shellGenerationSettingsCommands->AttachSelectionInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildSelectionInteractionContext();
            }

            return ::Stereo2Spatial::ShellSelectionInteractionContext{};
        });
    m_shellGenerationSettingsCommands->AttachSelectGenerationModelHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            winrt::Stereo2Spatial::ModelInventoryItem const& value)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteSelectedModelInteraction(
                    context,
                    self->m_generationAssetsDomainState.selectedModel,
                    self->m_generationAssetsDomainState.selectedModelPath,
                    value,
                    true,
                    true);
            }
        });
    m_shellGenerationSettingsCommands->AttachRequestFullModelInventoryLoadHandler(
        [weak]() -> bool
        {
            if (auto self = weak.get())
            {
                if (self->m_configurationDomainState.loadFullModelInventoryInSettings)
                {
                    return false;
                }

                self->m_configurationDomainState.loadFullModelInventoryInSettings = true;
                return true;
            }

            return false;
        });
    m_shellGenerationSettingsCommands->AttachQueueRefreshHandler(
        [weak](winrt::hstring const& summary)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
                    self->BuildRefreshInteractionContext(),
                    summary);
            }
        });
    m_shellGenerationSettingsCommands->AttachDownloadRecommendedModelHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    generationAssetsDomainState->recommendedModelDownloadOperation,
                    generationAssetsDomainState->operationState.downloadRecommendedModelInFlight,
                    [self, generationAssetsDomainState]()
                    {
                        return ::Stereo2Spatial::ExecuteDownloadRecommendedModelCommandAsync(
                            ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
                                self->BuildGenerationAssetRuntimeServices()),
                            ::Stereo2Spatial::BindShellGenerationAssetOperationState(
                                generationAssetsDomainState->operationState));
                    },
                    [generationAssetsDomainState](auto&)
                    {
                        generationAssetsDomainState->recommendedModelDownloadOperation = nullptr;
                    });
            }
        });
    m_shellGenerationSettingsCommands->AttachDownloadCatalogModelHandler(
        [weak](std::wstring modelId)
        {
            if (auto self = weak.get())
            {
                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    generationAssetsDomainState->recommendedModelDownloadOperation,
                    generationAssetsDomainState->operationState.downloadRecommendedModelInFlight,
                    [self, generationAssetsDomainState, modelId = std::move(modelId)]()
                    {
                        return ::Stereo2Spatial::ExecuteDownloadCatalogModelCommandAsync(
                            ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
                                self->BuildGenerationAssetRuntimeServices()),
                            ::Stereo2Spatial::BindShellGenerationAssetOperationState(
                                generationAssetsDomainState->operationState),
                            modelId);
                    },
                    [generationAssetsDomainState](auto&)
                    {
                        generationAssetsDomainState->recommendedModelDownloadOperation = nullptr;
                    });
            }
        });
    m_shellGenerationSettingsCommands->AttachImportModelHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                self->ShellNavigationView().SelectedItem(self->ShellNavigationView().SettingsItem());
                self->ApplySectionSelection(::Stereo2Spatial::ShellViewSection::Settings);

                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                [self, generationAssetsDomainState]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteImportModelCommandAsync(
                        ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
                            self->BuildGenerationAssetRuntimeServices()),
                        ::Stereo2Spatial::BindShellGenerationAssetOperationState(
                            generationAssetsDomainState->operationState));
                }();
            }
        });
    m_shellGenerationSettingsCommands->AttachImportHrtfHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                self->ShellNavigationView().SelectedItem(self->ShellNavigationView().SettingsItem());
                self->ApplySectionSelection(::Stereo2Spatial::ShellViewSection::Settings);

                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                [self, generationAssetsDomainState]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteImportHrtfCommandAsync(
                        ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
                            self->BuildGenerationAssetRuntimeServices()),
                        ::Stereo2Spatial::BindShellGenerationAssetOperationState(
                            generationAssetsDomainState->operationState));
                }();
            }
        });
    m_shellGenerationSettingsCommands->AttachCancelRecommendedModelDownloadHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                ::Stereo2Spatial::CancelRetainedAsyncAction(
                    generationAssetsDomainState->recommendedModelDownloadOperation,
                    generationAssetsDomainState->operationState.downloadRecommendedModelInFlight,
                    L"Cancelling model download...",
                    [self](winrt::hstring const& summary)
                    {
                        self->UpdateActionSummary(summary);
                    });
            }
        });
    m_shellGenerationSettingsCommands->AttachToggleSelectedModelResidencyHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                auto* const generationAssetsDomainState = &self->m_generationAssetsDomainState;
                [self, generationAssetsDomainState]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteToggleModelResidencyCommandAsync(
                        ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
                            self->BuildGenerationAssetRuntimeServices()),
                        ::Stereo2Spatial::BindShellGenerationAssetOperationState(
                            generationAssetsDomainState->operationState));
                }();
            }
        });
}
} // namespace winrt::Stereo2Spatial::implementation
