#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>

namespace Stereo2Spatial
{
enum class ShellLibraryPlaybackMode : int;
struct ShellCatalogReadAccess;
struct ShellLibraryInteractionContext;
struct ShellListViewportInteractionContext;
struct ShellPlaybackInteractionContext;
struct ShellSectionReadAccess;
struct ShellSelectionInteractionContext;

class ShellLibraryActionCommands
{
  public:
    virtual ~ShellLibraryActionCommands() = default;

    virtual void StartLibraryTrackPlayback(int64_t trackId, ShellLibraryPlaybackMode mode) const = 0;
    virtual void QueueLibraryTrack(int64_t trackId) const = 0;
    virtual void QueueLibraryTrackWithGenerationSettings(int64_t trackId) const = 0;
    virtual void ClearLibraryTrackSelectionAction() const = 0;
    virtual void QueueSelectedLibraryTracksAction() const = 0;
    virtual void QueueSelectedLibraryTracksWithGenerationSettingsAction() const = 0;
    virtual void DeleteSelectedSpatialArtifactsAction() const = 0;
    virtual void DeleteSelectedBinauralArtifactsAction() const = 0;
};

class ShellLibrarySelectionCommands
{
  public:
    virtual ~ShellLibrarySelectionCommands() = default;

    virtual void LoadLibraryTracksViewport(
        winrt::Windows::Foundation::IInspectable const& viewport) const = 0;
    virtual void UnloadLibraryTracksViewport() const = 0;
    virtual void ApplyLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& selectedItem,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const = 0;
    virtual void SelectAllLibraryTracks() const = 0;
    virtual void SyncSelectedLibraryTrackIds(
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const = 0;
    virtual void SetSelectedLibraryTrack(
        winrt::Windows::Foundation::IInspectable const& value,
        bool announceSelection) const = 0;
    virtual void ClearSelectedLibraryTrack(bool announceSelection) const = 0;
    virtual void RestoreLibraryTrackSelection(
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<int64_t> selectedLibraryTrackIds) const = 0;
};

class ShellLibraryActionCommandAdapter final : public ShellLibraryActionCommands
{
  public:
    void AttachLibraryInteractionContextFactory(
        std::function<ShellLibraryInteractionContext()> factory);
    void AttachPlaybackInteractionContextFactory(
        std::function<ShellPlaybackInteractionContext()> factory);

    void StartLibraryTrackPlayback(int64_t trackId, ShellLibraryPlaybackMode mode) const override;
    void QueueLibraryTrack(int64_t trackId) const override;
    void QueueLibraryTrackWithGenerationSettings(int64_t trackId) const override;
    void ClearLibraryTrackSelectionAction() const override;
    void QueueSelectedLibraryTracksAction() const override;
    void QueueSelectedLibraryTracksWithGenerationSettingsAction() const override;
    void DeleteSelectedSpatialArtifactsAction() const override;
    void DeleteSelectedBinauralArtifactsAction() const override;

  private:
    [[nodiscard]] bool TryBuildLibraryInteractionContext(
        ShellLibraryInteractionContext& context) const;
    [[nodiscard]] bool TryBuildPlaybackInteractionContext(
        ShellPlaybackInteractionContext& context) const;

    std::function<ShellLibraryInteractionContext()> m_buildLibraryInteractionContext;
    std::function<ShellPlaybackInteractionContext()> m_buildPlaybackInteractionContext;
};

class ShellLibrarySelectionCommandAdapter final : public ShellLibrarySelectionCommands
{
  public:
    void AttachSectionReadAccess(std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess) noexcept;
    void AttachCatalogReadAccess(std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept;
    void AttachLibraryInteractionContextFactory(
        std::function<ShellLibraryInteractionContext()> factory);
    void AttachSelectionInteractionContextFactory(
        std::function<ShellSelectionInteractionContext()> factory);
    void AttachLibraryTrackViewportInteractionContextFactory(
        std::function<ShellListViewportInteractionContext()> factory);
    void AttachLoadLibraryTracksViewportHandler(
        std::function<void(
            ShellListViewportInteractionContext const&,
            winrt::Windows::Foundation::IInspectable const& viewport)>
            handler);
    void AttachUnloadLibraryTracksViewportHandler(
        std::function<void(ShellListViewportInteractionContext const&)> handler);
    void AttachApplyLibraryTrackSelectionChangedHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            winrt::Windows::Foundation::IInspectable const& selectedItem,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
            handler);
    void AttachSyncSelectedLibraryTrackIdsHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
            handler);
    void AttachSetSelectedLibraryTrackHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            winrt::Windows::Foundation::IInspectable const& value,
            bool announceSelection)>
            handler);
    void AttachClearSelectedLibraryTrackHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            bool announceSelection)>
            handler);
    void AttachRestoreLibraryTrackSelectionHandler(
        std::function<void(
            ShellSelectionInteractionContext const&,
            std::optional<uint32_t> primaryLibraryTrackIndex,
            std::vector<int64_t> selectedLibraryTrackIds)>
            handler);

    void LoadLibraryTracksViewport(
        winrt::Windows::Foundation::IInspectable const& viewport) const override;
    void UnloadLibraryTracksViewport() const override;
    void ApplyLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& selectedItem,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const override;
    void SelectAllLibraryTracks() const override;
    void SyncSelectedLibraryTrackIds(
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const override;
    void SetSelectedLibraryTrack(
        winrt::Windows::Foundation::IInspectable const& value,
        bool announceSelection) const override;
    void ClearSelectedLibraryTrack(bool announceSelection) const override;
    void RestoreLibraryTrackSelection(
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<int64_t> selectedLibraryTrackIds) const override;

  private:
    [[nodiscard]] bool TryBuildLibraryInteractionContext(
        ShellLibraryInteractionContext& context) const;
    [[nodiscard]] bool TryBuildSelectionInteractionContext(
        ShellSelectionInteractionContext& context) const;
    [[nodiscard]] bool TryBuildLibraryTrackViewportInteractionContext(
        ShellListViewportInteractionContext& context) const;

    std::weak_ptr<ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<ShellCatalogReadAccess> m_catalogReadAccess;
    std::function<ShellLibraryInteractionContext()> m_buildLibraryInteractionContext;
    std::function<ShellSelectionInteractionContext()> m_buildSelectionInteractionContext;
    std::function<ShellListViewportInteractionContext()> m_buildLibraryTrackViewportInteractionContext;
    std::function<void(
        ShellListViewportInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& viewport)>
        m_loadLibraryTracksViewport;
    std::function<void(ShellListViewportInteractionContext const&)> m_unloadLibraryTracksViewport;
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& selectedItem,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
        m_applyLibraryTrackSelectionChanged;
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
        m_syncSelectedLibraryTrackIds;
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& value,
        bool announceSelection)>
        m_setSelectedLibraryTrack;
    std::function<void(
        ShellSelectionInteractionContext const&,
        bool announceSelection)>
        m_clearSelectedLibraryTrack;
    std::function<void(
        ShellSelectionInteractionContext const&,
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<int64_t> selectedLibraryTrackIds)>
        m_restoreLibraryTrackSelection;
};
} // namespace Stereo2Spatial
