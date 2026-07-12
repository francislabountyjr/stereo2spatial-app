#include "pch.h"

#include "Shell/Settings/SettingsCommands.h"

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Infrastructure/ShellRetainedAsyncActionUtilities.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsInteractionHandlers.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"

namespace
{
[[nodiscard]] bool CanMutateGenerationDefaults(
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess) noexcept
{
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    return catalogDomainState != nullptr &&
           !catalogDomainState->snapshotPublicationOperationState.applyingSnapshot;
}

[[nodiscard]] bool ColorsMatch(
    winrt::Windows::UI::Color const& left,
    winrt::Windows::UI::Color const& right) noexcept
{
    return left.A == right.A &&
           left.R == right.R &&
           left.G == right.G &&
           left.B == right.B;
}
} // namespace

namespace Stereo2Spatial
{
void ShellGenerationSettingsCommandAdapter::AttachSectionReadAccess(
    std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess) noexcept
{
    m_sectionReadAccess = sectionReadAccess;
}

void ShellGenerationSettingsCommandAdapter::AttachCatalogReadAccess(
    std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept
{
    m_catalogReadAccess = catalogReadAccess;
}

void ShellGenerationSettingsCommandAdapter::AttachConfigurationReadAccess(
    std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess) noexcept
{
    m_configurationReadAccess = configurationReadAccess;
}

void ShellBehaviorSettingsCommandAdapter::AttachSettingsInteractionContextFactory(
    std::function<ShellSettingsInteractionContext()> factory)
{
    m_buildSettingsInteractionContext = std::move(factory);
}

void ShellBehaviorSettingsCommandAdapter::SetRestoreLastSessionEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteRestoreLastSessionSettingInteraction(context, value);
}

void ShellBehaviorSettingsCommandAdapter::SetAutoDeleteSpatialArtifactEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteAutoDeleteSpatialArtifactSettingInteraction(context, value);
}

void ShellBehaviorSettingsCommandAdapter::SetAutoSkipBinauralArtifactEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteAutoSkipBinauralArtifactSettingInteraction(context, value);
}

void ShellBehaviorSettingsCommandAdapter::SetQueueCompletionNotificationsEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteQueueCompletionNotificationsSettingInteraction(context, value);
}

bool ShellBehaviorSettingsCommandAdapter::TryBuildSettingsInteractionContext(
    ShellSettingsInteractionContext& context) const
{
    if (!m_buildSettingsInteractionContext)
    {
        return false;
    }

    context = m_buildSettingsInteractionContext();
    return context.settingsCoordinator != nullptr &&
           context.settingsStore != nullptr;
}

void ShellDiagnosticsCommandAdapter::AttachSettingsInteractionContextFactory(
    std::function<ShellSettingsInteractionContext()> factory)
{
    m_buildSettingsInteractionContext = std::move(factory);
}

void ShellDiagnosticsCommandAdapter::AttachOpenDiagnosticsStateFolderHandler(
    std::function<void()> handler)
{
    m_openDiagnosticsStateFolder = std::move(handler);
}

void ShellDiagnosticsCommandAdapter::AttachOpenDiagnosticsLogsFolderHandler(
    std::function<void()> handler)
{
    m_openDiagnosticsLogsFolder = std::move(handler);
}

void ShellDiagnosticsCommandAdapter::AttachExportDiagnosticsPackageHandler(
    std::function<void()> handler)
{
    m_exportDiagnosticsPackage = std::move(handler);
}

void ShellDiagnosticsCommandAdapter::SetCollectStartupTracesEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteCollectStartupTracesSettingInteraction(context, value);
}

void ShellDiagnosticsCommandAdapter::SetCollectCrashDumpsEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteCollectCrashDumpsSettingInteraction(context, value);
}

void ShellDiagnosticsCommandAdapter::OpenDiagnosticsStateFolder() const
{
    if (m_openDiagnosticsStateFolder)
    {
        m_openDiagnosticsStateFolder();
    }
}

void ShellDiagnosticsCommandAdapter::OpenDiagnosticsLogsFolder() const
{
    if (m_openDiagnosticsLogsFolder)
    {
        m_openDiagnosticsLogsFolder();
    }
}

void ShellDiagnosticsCommandAdapter::ExportDiagnosticsPackage() const
{
    if (m_exportDiagnosticsPackage)
    {
        m_exportDiagnosticsPackage();
    }
}

bool ShellDiagnosticsCommandAdapter::TryBuildSettingsInteractionContext(
    ShellSettingsInteractionContext& context) const
{
    if (!m_buildSettingsInteractionContext)
    {
        return false;
    }

    context = m_buildSettingsInteractionContext();
    return context.settingsCoordinator != nullptr &&
           context.settingsStore != nullptr;
}

void ShellGenerationSettingsCommandAdapter::AttachSettingsInteractionContextFactory(
    std::function<ShellSettingsInteractionContext()> factory)
{
    m_buildSettingsInteractionContext = std::move(factory);
}

void ShellGenerationSettingsCommandAdapter::AttachSelectionInteractionContextFactory(
    std::function<ShellSelectionInteractionContext()> factory)
{
    m_buildSelectionInteractionContext = std::move(factory);
}

void ShellGenerationSettingsCommandAdapter::AttachQueueRefreshHandler(
    std::function<void(winrt::hstring const&)> handler)
{
    m_queueRefresh = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachSelectGenerationModelHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Stereo2Spatial::ModelInventoryItem const&)>
        handler)
{
    m_selectGenerationModel = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachRequestFullModelInventoryLoadHandler(
    std::function<bool()> handler)
{
    m_requestFullModelInventoryLoad = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachDownloadRecommendedModelHandler(
    std::function<void()> handler)
{
    m_downloadRecommendedModel = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachDownloadCatalogModelHandler(
    std::function<void(std::wstring modelId)> handler)
{
    m_downloadCatalogModel = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachImportModelHandler(
    std::function<void()> handler)
{
    m_importModel = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachImportHrtfHandler(
    std::function<void()> handler)
{
    m_importHrtf = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachCancelRecommendedModelDownloadHandler(
    std::function<void()> handler)
{
    m_cancelRecommendedModelDownload = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::AttachToggleSelectedModelResidencyHandler(
    std::function<void()> handler)
{
    m_toggleSelectedModelResidency = std::move(handler);
}

void ShellGenerationSettingsCommandAdapter::SelectGenerationModel(
    winrt::Stereo2Spatial::ModelInventoryItem const& value) const
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const currentSection =
        sectionReadAccess ? sectionReadAccess->CurrentSection() : nullptr;
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (currentSection == nullptr ||
        catalogDomainState == nullptr ||
        !m_selectGenerationModel)
    {
        return;
    }

    if (*currentSection != ShellViewSection::Settings ||
        catalogDomainState->snapshotPublicationOperationState.applyingSnapshot)
    {
        return;
    }

    ShellSelectionInteractionContext context{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_selectGenerationModel(context, value);
}

void ShellGenerationSettingsCommandAdapter::LoadFullModelInventoryInSettings() const
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const* const currentSection =
        sectionReadAccess ? sectionReadAccess->CurrentSection() : nullptr;
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    auto const* const configurationDomainState =
        configurationReadAccess ? configurationReadAccess->ConfigurationDomainState() : nullptr;
    if (currentSection == nullptr ||
        catalogDomainState == nullptr ||
        configurationDomainState == nullptr ||
        !m_requestFullModelInventoryLoad)
    {
        return;
    }

    auto const& snapshotState = catalogDomainState->snapshotState;
    if (*currentSection != ShellViewSection::Settings ||
        catalogDomainState->snapshotPublicationOperationState.applyingSnapshot ||
        !snapshotState.HasLoadedSnapshot() ||
        snapshotState.LatestSnapshot().modelInventoryFullyLoaded ||
        configurationDomainState->loadFullModelInventoryInSettings)
    {
        return;
    }

    if (!m_requestFullModelInventoryLoad())
    {
        return;
    }

    if (m_queueRefresh)
    {
        m_queueRefresh(winrt::hstring{L"Loading models..."});
    }
}

void ShellGenerationSettingsCommandAdapter::DownloadRecommendedModel() const
{
    if (m_downloadRecommendedModel)
    {
        m_downloadRecommendedModel();
    }
}

void ShellGenerationSettingsCommandAdapter::DownloadCatalogModel(std::wstring modelId) const
{
    if (m_downloadCatalogModel)
    {
        m_downloadCatalogModel(std::move(modelId));
    }
}

void ShellGenerationSettingsCommandAdapter::ImportModel() const
{
    if (m_importModel)
    {
        m_importModel();
    }
}

void ShellGenerationSettingsCommandAdapter::ImportHrtf() const
{
    if (m_importHrtf)
    {
        m_importHrtf();
    }
}

void ShellGenerationSettingsCommandAdapter::CancelRecommendedModelDownload() const
{
    if (m_cancelRecommendedModelDownload)
    {
        m_cancelRecommendedModelDownload();
    }
}

void ShellGenerationSettingsCommandAdapter::ToggleSelectedModelResidency() const
{
    if (m_toggleSelectedModelResidency)
    {
        m_toggleSelectedModelResidency();
    }
}

void ShellGenerationSettingsCommandAdapter::SetPreferGpuEnabled(bool const value) const
{
    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecutePreferGpuSettingInteraction(context, value);
}

void ShellGenerationSettingsCommandAdapter::SetGenerationSolverSelectionIndex(int32_t const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationSolverSelectionInteraction(
        context,
        ::Stereo2Spatial::ShellSettingsCoordinator::GenerationSolverIdForSelectionIndex(value));
}

void ShellGenerationSettingsCommandAdapter::SetGenerationSolverSteps(double const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationSolverStepsInteraction(context, value);
}

void ShellGenerationSettingsCommandAdapter::SetGenerationSamplingOrderSelectionIndex(
    int32_t const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationSamplingOrderSelectionInteraction(
        context,
        ::Stereo2Spatial::ShellSettingsCoordinator::GenerationSamplingOrderIdForSelectionIndex(value));
}

void ShellGenerationSettingsCommandAdapter::SetGenerationSeed(double const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationSeedInteraction(context, value);
}

void ShellGenerationSettingsCommandAdapter::SetGenerationMixStylePresetSelectionIndex(
    int32_t const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationMixStyleModeSelectionInteraction(
        context,
        ::Stereo2Spatial::ShellSettingsCoordinator::GenerationMixStyleModeIdForSelectionIndex(value));
}

void ShellGenerationSettingsCommandAdapter::SetGenerationMixStyleControlValue(
    std::wstring controlId,
    double const value) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    if (!CanMutateGenerationDefaults(catalogReadAccess))
    {
        return;
    }

    ShellSettingsInteractionContext context{};
    if (!TryBuildSettingsInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteGenerationMixStyleControlValueInteraction(
        context,
        controlId,
        value);
}

bool ShellGenerationSettingsCommandAdapter::TryBuildSettingsInteractionContext(
    ShellSettingsInteractionContext& context) const
{
    if (!m_buildSettingsInteractionContext)
    {
        return false;
    }

    context = m_buildSettingsInteractionContext();
    return context.settingsCoordinator != nullptr &&
           context.settingsStore != nullptr;
}

bool ShellGenerationSettingsCommandAdapter::TryBuildSelectionInteractionContext(
    ShellSelectionInteractionContext& context) const
{
    if (!m_buildSelectionInteractionContext)
    {
        return false;
    }

    context = m_buildSelectionInteractionContext();
    return static_cast<bool>(context.raisePropertyChanged) &&
           static_cast<bool>(context.updateActionSummary) &&
           static_cast<bool>(context.saveString);
}

void ShellThemeCommandAdapter::AttachConfigurationReadAccess(
    std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess) noexcept
{
    m_configurationReadAccess = configurationReadAccess;
}

void ShellThemeCommandAdapter::AttachQueueThemePresetSelectionStateHandler(
    std::function<std::optional<std::wstring>(std::wstring presetId, bool isDropDownOpen)> handler)
{
    m_queueThemePresetSelectionState = std::move(handler);
}

void ShellThemeCommandAdapter::AttachTakePendingThemePresetSelectionStateHandler(
    std::function<std::optional<std::wstring>()> handler)
{
    m_takePendingThemePresetSelectionState = std::move(handler);
}

void ShellThemeCommandAdapter::AttachThemeInteractionContextFactory(
    std::function<ShellThemeInteractionContext()> factory)
{
    m_buildThemeInteractionContext = std::move(factory);
}

void ShellThemeCommandAdapter::AttachApplyPendingThemePresetSelectionHandler(
    std::function<void(std::wstring presetId)> handler)
{
    m_applyPendingThemePresetSelection = std::move(handler);
}

void ShellThemeCommandAdapter::AttachSetThemeColorHandler(
    std::function<void(std::wstring roleId, winrt::Windows::UI::Color color)> handler)
{
    m_setThemeColor = std::move(handler);
}

void ShellThemeCommandAdapter::QueueOrApplyThemePresetSelection(
    std::wstring presetId,
    bool const isDropDownOpen) const
{
    if (!m_queueThemePresetSelectionState)
    {
        return;
    }

    auto presetIdToApply = m_queueThemePresetSelectionState(
        presetId,
        isDropDownOpen);
    if (!presetIdToApply.has_value())
    {
        return;
    }

    ShellThemeInteractionContext context{};
    if (!TryBuildThemeInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteThemePresetSelectionInteraction(
        context,
        *presetIdToApply,
        true);
}

void ShellThemeCommandAdapter::ApplyPendingThemePresetSelection() const
{
    if (!m_takePendingThemePresetSelectionState)
    {
        return;
    }

    auto const presetId = m_takePendingThemePresetSelectionState();
    if (!presetId.has_value())
    {
        return;
    }

    if (m_applyPendingThemePresetSelection)
    {
        m_applyPendingThemePresetSelection(*presetId);
    }
}

void ShellThemeCommandAdapter::ResetCustomTheme() const
{
    ShellThemeInteractionContext context{};
    if (!TryBuildThemeInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteResetCustomThemeInteraction(context);
}

void ShellThemeCommandAdapter::SetThemeColor(
    std::wstring roleId,
    winrt::Windows::UI::Color const color) const
{
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    if (!configurationReadAccess ||
        configurationReadAccess->ConfigurationDomainState() == nullptr)
    {
        return;
    }

    auto const currentColor =
        configurationReadAccess->ConfigurationDomainState()->themeCoordinator.TryEditableThemeRoleColor(roleId);
    if (!currentColor.has_value() || ColorsMatch(*currentColor, color))
    {
        return;
    }

    if (m_setThemeColor)
    {
        m_setThemeColor(std::move(roleId), color);
    }
}

bool ShellThemeCommandAdapter::TryBuildThemeInteractionContext(
    ShellThemeInteractionContext& context) const
{
    if (!m_buildThemeInteractionContext)
    {
        return false;
    }

    context = m_buildThemeInteractionContext();
    return context.themeCoordinator != nullptr &&
           context.settingsStore != nullptr;
}
} // namespace Stereo2Spatial
