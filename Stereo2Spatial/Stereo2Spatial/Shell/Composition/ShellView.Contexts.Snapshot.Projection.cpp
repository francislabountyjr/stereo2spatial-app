#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigureCatalogProjectionLoaderContext(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext& context);

void ConfigureCatalogProjectionViewContext(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext& context,
    std::function<::Stereo2Spatial::ShellCatalogCollectionPresenterContext()> const& buildCatalogCollectionPresenterContext,
    std::function<::Stereo2Spatial::ShellSnapshotPublicationCommandContext()> const& buildSnapshotPublicationCommandContext,
    uint32_t initialLibraryTrackPageSize,
    uint32_t initialHistoryJobPageSize);
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellCatalogProjectionCommandContext ShellView::BuildCatalogProjectionCommandContext()
{
    auto const buildCatalogCollectionPresenterContext =
        [this]()
    {
        return BuildCatalogCollectionPresenterContext();
    };
    auto const buildSnapshotPublicationCommandContext =
        [this]()
    {
        return BuildSnapshotPublicationCommandContext();
    };
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext context{
        .stateRootPath = m_configurationDomainState.stateRootPath,
        .snapshotState = m_catalogDomainState.snapshotState,
    };

    context.currentProjectionOptions =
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
    };
    context.updateActionSummary =
        [this](hstring const& summary)
    {
        UpdateActionSummary(summary);
    };
    context.reportUnexpectedAsyncFailure =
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
    ConfigureCatalogProjectionLoaderContext(context);
    ConfigureCatalogProjectionViewContext(
        context,
        buildCatalogCollectionPresenterContext,
        buildSnapshotPublicationCommandContext,
        kInitialLibraryTrackPageSize,
        kInitialHistoryJobPageSize);
    return context;
}
} // namespace winrt::Stereo2Spatial::implementation
