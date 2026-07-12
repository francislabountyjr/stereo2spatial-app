#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include <winrt/Windows.UI.h>

#include "Shell/Catalog/Models/ModelInventoryItem.h"

namespace Stereo2Spatial
{
struct ShellCatalogReadAccess;
struct ShellConfigurationReadAccess;
struct ShellRefreshInteractionContext;
struct ShellSectionReadAccess;
struct ShellSelectionInteractionContext;
struct ShellSettingsInteractionContext;
struct ShellThemeInteractionContext;

class ShellBehaviorSettingsCommands
{
  public:
    virtual ~ShellBehaviorSettingsCommands() = default;

    virtual void SetRestoreLastSessionEnabled(bool value) const = 0;
    virtual void SetAutoDeleteSpatialArtifactEnabled(bool value) const = 0;
    virtual void SetAutoSkipBinauralArtifactEnabled(bool value) const = 0;
    virtual void SetQueueCompletionNotificationsEnabled(bool value) const = 0;
};

class ShellDiagnosticsCommands
{
  public:
    virtual ~ShellDiagnosticsCommands() = default;

    virtual void SetCollectStartupTracesEnabled(bool value) const = 0;
    virtual void SetCollectCrashDumpsEnabled(bool value) const = 0;
    virtual void OpenDiagnosticsStateFolder() const = 0;
    virtual void OpenDiagnosticsLogsFolder() const = 0;
    virtual void ExportDiagnosticsPackage() const = 0;
};

class ShellGenerationSettingsCommands
{
  public:
    virtual ~ShellGenerationSettingsCommands() = default;

    virtual void SelectGenerationModel(winrt::Stereo2Spatial::ModelInventoryItem const& value) const = 0;
    virtual void LoadFullModelInventoryInSettings() const = 0;
    virtual void DownloadRecommendedModel() const = 0;
    virtual void DownloadCatalogModel(std::wstring modelId) const = 0;
    virtual void ImportModel() const = 0;
    virtual void ImportHrtf() const = 0;
    virtual void CancelRecommendedModelDownload() const = 0;
    virtual void ToggleSelectedModelResidency() const = 0;
    virtual void SetPreferGpuEnabled(bool value) const = 0;
    virtual void SetGenerationSolverSelectionIndex(int32_t value) const = 0;
    virtual void SetGenerationSolverSteps(double value) const = 0;
    virtual void SetGenerationSamplingOrderSelectionIndex(int32_t value) const = 0;
    virtual void SetGenerationSeed(double value) const = 0;
    virtual void SetGenerationMixStylePresetSelectionIndex(int32_t value) const = 0;
    virtual void SetGenerationMixStyleControlValue(
        std::wstring controlId,
        double value) const = 0;
};

class ShellThemeCommands
{
  public:
    virtual ~ShellThemeCommands() = default;

    virtual void QueueOrApplyThemePresetSelection(std::wstring presetId, bool isDropDownOpen) const = 0;
    virtual void ApplyPendingThemePresetSelection() const = 0;
    virtual void ResetCustomTheme() const = 0;
    virtual void SetThemeColor(std::wstring roleId, winrt::Windows::UI::Color color) const = 0;
};

class ShellBehaviorSettingsCommandAdapter final : public ShellBehaviorSettingsCommands
{
  public:
    void AttachSettingsInteractionContextFactory(
        std::function<ShellSettingsInteractionContext()> factory);

    void SetRestoreLastSessionEnabled(bool value) const override;
    void SetAutoDeleteSpatialArtifactEnabled(bool value) const override;
    void SetAutoSkipBinauralArtifactEnabled(bool value) const override;
    void SetQueueCompletionNotificationsEnabled(bool value) const override;

  private:
    [[nodiscard]] bool TryBuildSettingsInteractionContext(
        ShellSettingsInteractionContext& context) const;

    std::function<ShellSettingsInteractionContext()> m_buildSettingsInteractionContext;
};

class ShellDiagnosticsCommandAdapter final : public ShellDiagnosticsCommands
{
  public:
    void AttachSettingsInteractionContextFactory(
        std::function<ShellSettingsInteractionContext()> factory);
    void AttachOpenDiagnosticsStateFolderHandler(std::function<void()> handler);
    void AttachOpenDiagnosticsLogsFolderHandler(std::function<void()> handler);
    void AttachExportDiagnosticsPackageHandler(std::function<void()> handler);

    void SetCollectStartupTracesEnabled(bool value) const override;
    void SetCollectCrashDumpsEnabled(bool value) const override;
    void OpenDiagnosticsStateFolder() const override;
    void OpenDiagnosticsLogsFolder() const override;
    void ExportDiagnosticsPackage() const override;

  private:
    [[nodiscard]] bool TryBuildSettingsInteractionContext(
        ShellSettingsInteractionContext& context) const;

    std::function<ShellSettingsInteractionContext()> m_buildSettingsInteractionContext;
    std::function<void()> m_openDiagnosticsStateFolder;
    std::function<void()> m_openDiagnosticsLogsFolder;
    std::function<void()> m_exportDiagnosticsPackage;
};

class ShellGenerationSettingsCommandAdapter final : public ShellGenerationSettingsCommands
{
  public:
    void AttachSectionReadAccess(std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess) noexcept;
    void AttachCatalogReadAccess(std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept;
    void AttachConfigurationReadAccess(
        std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess) noexcept;
    void AttachSettingsInteractionContextFactory(
        std::function<ShellSettingsInteractionContext()> factory);
    void AttachSelectionInteractionContextFactory(
        std::function<ShellSelectionInteractionContext()> factory);
    void AttachQueueRefreshHandler(std::function<void(winrt::hstring const&)> handler);
    void AttachSelectGenerationModelHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            winrt::Stereo2Spatial::ModelInventoryItem const&)>
            handler);
    void AttachRequestFullModelInventoryLoadHandler(std::function<bool()> handler);
    void AttachDownloadRecommendedModelHandler(std::function<void()> handler);
    void AttachDownloadCatalogModelHandler(std::function<void(std::wstring modelId)> handler);
    void AttachImportModelHandler(std::function<void()> handler);
    void AttachImportHrtfHandler(std::function<void()> handler);
    void AttachCancelRecommendedModelDownloadHandler(std::function<void()> handler);
    void AttachToggleSelectedModelResidencyHandler(std::function<void()> handler);

    void SelectGenerationModel(winrt::Stereo2Spatial::ModelInventoryItem const& value) const override;
    void LoadFullModelInventoryInSettings() const override;
    void DownloadRecommendedModel() const override;
    void DownloadCatalogModel(std::wstring modelId) const override;
    void ImportModel() const override;
    void ImportHrtf() const override;
    void CancelRecommendedModelDownload() const override;
    void ToggleSelectedModelResidency() const override;
    void SetPreferGpuEnabled(bool value) const override;
    void SetGenerationSolverSelectionIndex(int32_t value) const override;
    void SetGenerationSolverSteps(double value) const override;
    void SetGenerationSamplingOrderSelectionIndex(int32_t value) const override;
    void SetGenerationSeed(double value) const override;
    void SetGenerationMixStylePresetSelectionIndex(int32_t value) const override;
    void SetGenerationMixStyleControlValue(
        std::wstring controlId,
        double value) const override;

  private:
    [[nodiscard]] bool TryBuildSettingsInteractionContext(
        ShellSettingsInteractionContext& context) const;
    [[nodiscard]] bool TryBuildSelectionInteractionContext(
        ShellSelectionInteractionContext& context) const;

    std::weak_ptr<ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<ShellConfigurationReadAccess> m_configurationReadAccess;
    std::function<ShellSettingsInteractionContext()> m_buildSettingsInteractionContext;
    std::function<ShellSelectionInteractionContext()> m_buildSelectionInteractionContext;
    std::function<void(winrt::hstring const&)> m_queueRefresh;
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Stereo2Spatial::ModelInventoryItem const&)>
        m_selectGenerationModel;
    std::function<bool()> m_requestFullModelInventoryLoad;
    std::function<void()> m_downloadRecommendedModel;
    std::function<void(std::wstring modelId)> m_downloadCatalogModel;
    std::function<void()> m_importModel;
    std::function<void()> m_importHrtf;
    std::function<void()> m_cancelRecommendedModelDownload;
    std::function<void()> m_toggleSelectedModelResidency;
};

class ShellThemeCommandAdapter final : public ShellThemeCommands
{
  public:
    void AttachConfigurationReadAccess(
        std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess) noexcept;
    void AttachQueueThemePresetSelectionStateHandler(
        std::function<std::optional<std::wstring>(std::wstring presetId, bool isDropDownOpen)> handler);
    void AttachTakePendingThemePresetSelectionStateHandler(
        std::function<std::optional<std::wstring>()> handler);
    void AttachThemeInteractionContextFactory(
        std::function<ShellThemeInteractionContext()> factory);
    void AttachApplyPendingThemePresetSelectionHandler(
        std::function<void(std::wstring presetId)> handler);
    void AttachSetThemeColorHandler(
        std::function<void(std::wstring roleId, winrt::Windows::UI::Color color)> handler);

    void QueueOrApplyThemePresetSelection(std::wstring presetId, bool isDropDownOpen) const override;
    void ApplyPendingThemePresetSelection() const override;
    void ResetCustomTheme() const override;
    void SetThemeColor(std::wstring roleId, winrt::Windows::UI::Color color) const override;

  private:
    [[nodiscard]] bool TryBuildThemeInteractionContext(
        ShellThemeInteractionContext& context) const;

    std::weak_ptr<ShellConfigurationReadAccess> m_configurationReadAccess;
    std::function<std::optional<std::wstring>(std::wstring presetId, bool isDropDownOpen)>
        m_queueThemePresetSelectionState;
    std::function<std::optional<std::wstring>()> m_takePendingThemePresetSelectionState;
    std::function<ShellThemeInteractionContext()> m_buildThemeInteractionContext;
    std::function<void(std::wstring presetId)> m_applyPendingThemePresetSelection;
    std::function<void(std::wstring roleId, winrt::Windows::UI::Color color)> m_setThemeColor;
};
} // namespace Stereo2Spatial
