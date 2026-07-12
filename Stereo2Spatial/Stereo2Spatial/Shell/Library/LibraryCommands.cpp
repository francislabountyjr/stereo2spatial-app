#include "pch.h"

#include "Shell/Library/LibraryCommands.h"

#include <utility>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Library/LibraryInteractionHandlers.h"
#include "Shell/Playback/PlaybackInteractionHandlers.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

using namespace winrt;

namespace Stereo2Spatial
{
void ShellLibraryActionCommandAdapter::AttachLibraryInteractionContextFactory(
    std::function<ShellLibraryInteractionContext()> factory)
{
    m_buildLibraryInteractionContext = std::move(factory);
}

void ShellLibraryActionCommandAdapter::AttachPlaybackInteractionContextFactory(
    std::function<ShellPlaybackInteractionContext()> factory)
{
    m_buildPlaybackInteractionContext = std::move(factory);
}

void ShellLibraryActionCommandAdapter::StartLibraryTrackPlayback(
    int64_t const trackId,
    ShellLibraryPlaybackMode const mode) const
{
    if (trackId <= 0)
    {
        return;
    }

    auto context = ShellPlaybackInteractionContext{};
    if (!TryBuildPlaybackInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteStartTrackPlaybackInteraction(
        context,
        trackId,
        mode);
}

void ShellLibraryActionCommandAdapter::QueueLibraryTrack(int64_t const trackId) const
{
    if (trackId <= 0)
    {
        return;
    }

    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteQueueLibraryTrackInteraction(
        context,
        trackId);
}

void ShellLibraryActionCommandAdapter::QueueLibraryTrackWithGenerationSettings(
    int64_t const trackId) const
{
    if (trackId <= 0)
    {
        return;
    }

    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    auto launch =
        [context = std::move(context), trackId]() -> winrt::fire_and_forget
    {
        co_await ::Stereo2Spatial::ExecuteQueueLibraryTrackWithGenerationSettingsInteractionAsync(
            context,
            trackId);
    };
    launch();
}

void ShellLibraryActionCommandAdapter::ClearLibraryTrackSelectionAction() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteClearLibraryTrackSelectionInteraction(context);
}

void ShellLibraryActionCommandAdapter::QueueSelectedLibraryTracksAction() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteQueueSelectedLibraryTracksInteraction(context);
}

void ShellLibraryActionCommandAdapter::QueueSelectedLibraryTracksWithGenerationSettingsAction() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    auto launch =
        [context = std::move(context)]() -> winrt::fire_and_forget
    {
        co_await ::Stereo2Spatial::ExecuteQueueSelectedLibraryTracksWithGenerationSettingsInteractionAsync(
            context);
    };
    launch();
}

void ShellLibraryActionCommandAdapter::DeleteSelectedSpatialArtifactsAction() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteDeleteSelectedSpatialArtifactsInteraction(context);
}

void ShellLibraryActionCommandAdapter::DeleteSelectedBinauralArtifactsAction() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteDeleteSelectedBinauralArtifactsInteraction(context);
}

bool ShellLibraryActionCommandAdapter::TryBuildLibraryInteractionContext(
    ShellLibraryInteractionContext& context) const
{
    if (!m_buildLibraryInteractionContext)
    {
        return false;
    }

    context = m_buildLibraryInteractionContext();
    return true;
}

bool ShellLibraryActionCommandAdapter::TryBuildPlaybackInteractionContext(
    ShellPlaybackInteractionContext& context) const
{
    if (!m_buildPlaybackInteractionContext)
    {
        return false;
    }

    context = m_buildPlaybackInteractionContext();
    return true;
}

void ShellLibrarySelectionCommandAdapter::AttachSectionReadAccess(
    std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess) noexcept
{
    m_sectionReadAccess = sectionReadAccess;
}

void ShellLibrarySelectionCommandAdapter::AttachCatalogReadAccess(
    std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept
{
    m_catalogReadAccess = catalogReadAccess;
}

void ShellLibrarySelectionCommandAdapter::AttachLibraryInteractionContextFactory(
    std::function<ShellLibraryInteractionContext()> factory)
{
    m_buildLibraryInteractionContext = std::move(factory);
}

void ShellLibrarySelectionCommandAdapter::AttachSelectionInteractionContextFactory(
    std::function<ShellSelectionInteractionContext()> factory)
{
    m_buildSelectionInteractionContext = std::move(factory);
}

void ShellLibrarySelectionCommandAdapter::AttachLibraryTrackViewportInteractionContextFactory(
    std::function<ShellListViewportInteractionContext()> factory)
{
    m_buildLibraryTrackViewportInteractionContext = std::move(factory);
}

void ShellLibrarySelectionCommandAdapter::AttachLoadLibraryTracksViewportHandler(
    std::function<void(
        ShellListViewportInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& viewport)>
        handler)
{
    m_loadLibraryTracksViewport = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachUnloadLibraryTracksViewportHandler(
    std::function<void(ShellListViewportInteractionContext const&)> handler)
{
    m_unloadLibraryTracksViewport = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachApplyLibraryTrackSelectionChangedHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& selectedItem,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
        handler)
{
    m_applyLibraryTrackSelectionChanged = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachSyncSelectedLibraryTrackIdsHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)>
        handler)
{
    m_syncSelectedLibraryTrackIds = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachSetSelectedLibraryTrackHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        winrt::Windows::Foundation::IInspectable const& value,
        bool announceSelection)>
        handler)
{
    m_setSelectedLibraryTrack = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachClearSelectedLibraryTrackHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        bool announceSelection)>
        handler)
{
    m_clearSelectedLibraryTrack = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::AttachRestoreLibraryTrackSelectionHandler(
    std::function<void(
        ShellSelectionInteractionContext const&,
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<int64_t> selectedLibraryTrackIds)>
        handler)
{
    m_restoreLibraryTrackSelection = std::move(handler);
}

void ShellLibrarySelectionCommandAdapter::LoadLibraryTracksViewport(
    winrt::Windows::Foundation::IInspectable const& viewport) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !viewport ||
        !m_loadLibraryTracksViewport)
    {
        return;
    }

    auto context = ShellListViewportInteractionContext{};
    if (!TryBuildLibraryTrackViewportInteractionContext(context))
    {
        return;
    }

    m_loadLibraryTracksViewport(context, viewport);
}

void ShellLibrarySelectionCommandAdapter::UnloadLibraryTracksViewport() const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !m_unloadLibraryTracksViewport)
    {
        return;
    }

    auto context = ShellListViewportInteractionContext{};
    if (!TryBuildLibraryTrackViewportInteractionContext(context))
    {
        return;
    }

    m_unloadLibraryTracksViewport(context);
}

void ShellLibrarySelectionCommandAdapter::ApplyLibraryTrackSelectionChanged(
    winrt::Windows::Foundation::IInspectable const& selectedItem,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const currentSection =
        sectionReadAccess ? sectionReadAccess->CurrentSection() : nullptr;
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (currentSection == nullptr ||
        catalogDomainState == nullptr ||
        !m_applyLibraryTrackSelectionChanged)
    {
        return;
    }

    if (*currentSection != ShellViewSection::Library ||
        catalogDomainState->snapshotPublicationOperationState.applyingSnapshot)
    {
        return;
    }

    auto context = ShellSelectionInteractionContext{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_applyLibraryTrackSelectionChanged(
        context,
        selectedItem,
        addedItems,
        selectedItems);
}

void ShellLibrarySelectionCommandAdapter::SelectAllLibraryTracks() const
{
    auto context = ShellLibraryInteractionContext{};
    if (!TryBuildLibraryInteractionContext(context))
    {
        return;
    }

    auto launch =
        [context = std::move(context)]() -> winrt::fire_and_forget
    {
        co_await ::Stereo2Spatial::ExecuteSelectAllLibraryTracksInteractionAsync(context);
    };
    launch();
}

void ShellLibrarySelectionCommandAdapter::SyncSelectedLibraryTrackIds(
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !m_syncSelectedLibraryTrackIds)
    {
        return;
    }

    auto context = ShellSelectionInteractionContext{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_syncSelectedLibraryTrackIds(context, selectedItems);
}

void ShellLibrarySelectionCommandAdapter::SetSelectedLibraryTrack(
    winrt::Windows::Foundation::IInspectable const& value,
    bool const announceSelection) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !m_setSelectedLibraryTrack)
    {
        return;
    }

    auto context = ShellSelectionInteractionContext{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_setSelectedLibraryTrack(
        context,
        value,
        announceSelection);
}

void ShellLibrarySelectionCommandAdapter::ClearSelectedLibraryTrack(
    bool const announceSelection) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !m_clearSelectedLibraryTrack)
    {
        return;
    }

    auto context = ShellSelectionInteractionContext{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_clearSelectedLibraryTrack(
        context,
        announceSelection);
}

void ShellLibrarySelectionCommandAdapter::RestoreLibraryTrackSelection(
    std::optional<uint32_t> const primaryLibraryTrackIndex,
    std::vector<int64_t> selectedLibraryTrackIds) const
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;
    if (catalogDomainState == nullptr ||
        !m_restoreLibraryTrackSelection)
    {
        return;
    }

    auto context = ShellSelectionInteractionContext{};
    if (!TryBuildSelectionInteractionContext(context))
    {
        return;
    }

    m_restoreLibraryTrackSelection(
        context,
        primaryLibraryTrackIndex,
        std::move(selectedLibraryTrackIds));
}

bool ShellLibrarySelectionCommandAdapter::TryBuildLibraryInteractionContext(
    ShellLibraryInteractionContext& context) const
{
    if (!m_buildLibraryInteractionContext)
    {
        return false;
    }

    context = m_buildLibraryInteractionContext();
    return true;
}

bool ShellLibrarySelectionCommandAdapter::TryBuildSelectionInteractionContext(
    ShellSelectionInteractionContext& context) const
{
    if (!m_buildSelectionInteractionContext)
    {
        return false;
    }

    context = m_buildSelectionInteractionContext();
    return true;
}

bool ShellLibrarySelectionCommandAdapter::TryBuildLibraryTrackViewportInteractionContext(
    ShellListViewportInteractionContext& context) const
{
    if (!m_buildLibraryTrackViewportInteractionContext)
    {
        return false;
    }

    context = m_buildLibraryTrackViewportInteractionContext();
    return true;
}
} // namespace Stereo2Spatial
