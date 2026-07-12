#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Snapshot/SnapshotPublicationCommands.h"
#include "Shell/Snapshot/SnapshotRefreshCommands.h"
#include "Shell/Snapshot/SnapshotRefreshRuntimeFactory.h"
#include "Shell/Startup/ShellStartupCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSnapshotRefreshRuntimeServices ShellView::BuildSnapshotRefreshRuntimeServices()
{
    auto services = ::Stereo2Spatial::ShellSnapshotRefreshRuntimeServices{
        .refreshCoordinator = m_catalogDomainState.refreshCoordinator,
        .startupCoordinator = m_configurationDomainState.startupCoordinator,
        .snapshotState = m_catalogDomainState.snapshotState,
        .stateRootPath = &m_configurationDomainState.stateRootPath,
        .managedModelsPath = &m_configurationDomainState.managedModelsPath,
        .hrtfAssetsPath = &m_configurationDomainState.hrtfAssetsPath,
        .outputsPath = &m_configurationDomainState.outputsPath,
        .logsPath = &m_configurationDomainState.logsPath,
        .initialLibraryTrackCount = kInitialLibraryTrackPageSize,
        .initialHistoryJobCount = kInitialHistoryJobPageSize,
        .currentSection =
            [this]()
        {
            return m_currentSection;
        },
        .selectedModelPath =
            [this]()
        {
            return m_generationAssetsDomainState.selectedModelPath;
        },
        .searchQuery =
            [this]()
        {
            return m_catalogDomainState.searchQuery;
        },
        .loadFullModelInventoryInSettings =
            [this]()
        {
            return m_configurationDomainState.loadFullModelInventoryInSettings;
        },
        .currentProjectionOptions =
            [this]()
        {
            ::Stereo2Spatial::ShellViewProjectionOptions options;
            options.searchQuery = m_catalogDomainState.searchQuery;
            options.autoDeleteSpatialArtifactEnabled =
                m_configurationDomainState.settingsCoordinator.AutoDeleteSpatialArtifactEnabled();
            options.autoSkipBinauralArtifactEnabled =
                m_configurationDomainState.settingsCoordinator.AutoSkipBinauralArtifactEnabled();
            auto const selectedModel = m_generationAssetsDomainState.selectedModel;
            if (selectedModel &&
                selectedModel.HasCapabilities() &&
                selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural)
            {
                options.outputMode = s2s::model::SpatialOutputMode::DirectBinaural;
            }
            return options;
        },
    };
    services.logStartupCheckpoint =
        [this](std::wstring_view const checkpoint, std::wstring_view const details)
    {
        LogStartupCheckpoint(checkpoint, details);
    };
    services.refreshSnapshotAsync =
        [weak = get_weak()]()
    {
        auto launch =
            [weak]() -> fire_and_forget
        {
            if (auto self = weak.get())
            {
                auto lifetime = self->get_strong();
                co_await ::Stereo2Spatial::ExecuteRefreshSnapshotCommandAsync(
                    self->BuildSnapshotRefreshCommandContext());
            }
        };
        launch();
    };
    services.reprojectSnapshotAsync =
        [weak = get_weak()]()
    {
        auto launch =
            [weak]() -> fire_and_forget
        {
            if (auto self = weak.get())
            {
                auto lifetime = self->get_strong();
                co_await ::Stereo2Spatial::ExecuteReprojectSnapshotCommandAsync(
                    self->BuildSnapshotRefreshCommandContext());
            }
        };
        launch();
    };
    services.restartRefreshTimer =
        [this]()
    {
        if (!m_lifecycleState.refreshTimer)
        {
            return false;
        }

        m_lifecycleState.refreshTimer.Stop();
        m_lifecycleState.refreshTimer.Start();
        return true;
    };
    services.publishSnapshot =
        [this](bool const raiseStablePropertyChanges)
    {
        ::Stereo2Spatial::ExecutePublishSnapshotCommand(
            BuildSnapshotPublicationCommandContext(),
            raiseStablePropertyChanges);
    };
    services.ensureStartupQueuePump =
        [this]()
    {
        ::Stereo2Spatial::ExecuteEnsureStartupQueuePumpCommand(
            BuildStartupQueuePumpContext());
    };
    services.updateActionSummary =
        [this](hstring const& summary)
    {
        UpdateActionSummary(summary);
    };
    services.reportUnexpectedAsyncFailure =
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
    };
    return services;
}
} // namespace winrt::Stereo2Spatial::implementation
