#include "pch.h"

#include "Shell/Theme/ThemeVisualProbeAdapter.h"

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Settings/ShellDiagnosticsSettingsCardView.xaml.h"
#include "Shell/Activity/ShellHistorySectionView.xaml.h"
#include "Shell/Library/ShellLibraryTracksPaneView.xaml.h"
#include "Shell/Playback/ShellPlaybackBarView.xaml.h"
#include "Shell/Activity/ShellQueueSectionView.xaml.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Theme/ShellThemeSettingsCardView.xaml.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;

namespace Stereo2Spatial
{
void ShellThemeVisualProbeAdapter::AttachDependencies(
    std::shared_ptr<ShellSectionReadAccess> const& sectionReadAccess,
    std::shared_ptr<ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess) noexcept
{
    if (m_sectionReadAccess.lock() == sectionReadAccess &&
        m_configurationReadAccess.lock() == configurationReadAccess &&
        m_catalogReadAccess.lock() == catalogReadAccess)
    {
        return;
    }

    m_sectionReadAccess = sectionReadAccess;
    m_configurationReadAccess = configurationReadAccess;
    m_catalogReadAccess = catalogReadAccess;
}

ShellThemeVisualProbeContext ShellThemeVisualProbeAdapter::BuildContext(
    std::wstring_view const operation,
    ShellThemeVisualProbeSources const& sources) const
{
    auto const sectionReadAccess = m_sectionReadAccess.lock();
    auto const configurationReadAccess = m_configurationReadAccess.lock();
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const* const currentSectionValue =
        sectionReadAccess ? sectionReadAccess->CurrentSection() : nullptr;
    auto const* const configurationDomainState =
        configurationReadAccess ? configurationReadAccess->ConfigurationDomainState() : nullptr;
    auto const* const catalogDomainState =
        catalogReadAccess ? catalogReadAccess->CatalogDomainState() : nullptr;

    TextBlock strongSample{nullptr};
    TextBlock mutedSample{nullptr};
    ComboBox themePresetComboBox{nullptr};
    if (auto const themeSettingsCard =
            sources.themeSettingsCardRoot.try_as<winrt::Stereo2Spatial::ShellThemeSettingsCardView>())
    {
        auto const themeSettingsCardImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellThemeSettingsCardView>(
                themeSettingsCard);
        strongSample = themeSettingsCardImplementation->ThemeTextStrongSampleTextBlockElement();
        mutedSample = themeSettingsCardImplementation->ThemeTextMutedSampleTextBlockElement();
        themePresetComboBox = themeSettingsCardImplementation->ThemePresetComboBoxElement();
    }

    Slider playbackSeekSlider{nullptr};
    Slider playbackVolumeSlider{nullptr};
    if (auto const playbackBar =
            sources.playbackBarRoot.try_as<winrt::Stereo2Spatial::ShellPlaybackBarView>())
    {
        auto const playbackBarImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellPlaybackBarView>(playbackBar);
        playbackSeekSlider = playbackBarImplementation->PlaybackSeekSliderElement();
        playbackVolumeSlider = playbackBarImplementation->PlaybackVolumeSliderElement();
    }

    ListView historyList{nullptr};
    if (auto const historySection =
            sources.historySectionRoot.try_as<winrt::Stereo2Spatial::ShellHistorySectionView>())
    {
        auto const historySectionImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellHistorySectionView>(historySection);
        historyList = historySectionImplementation->HistoryListViewElement();
    }

    ListView queueList{nullptr};
    if (auto const queueSection =
            sources.queueSectionRoot.try_as<winrt::Stereo2Spatial::ShellQueueSectionView>())
    {
        auto const queueSectionImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellQueueSectionView>(queueSection);
        queueList = queueSectionImplementation->LibraryQueueListViewElement();
    }

    ListView libraryList{nullptr};
    if (auto const libraryTracksPane =
            sources.libraryTracksPaneRoot.try_as<winrt::Stereo2Spatial::ShellLibraryTracksPaneView>())
    {
        auto const libraryTracksPaneImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellLibraryTracksPaneView>(
                libraryTracksPane);
        libraryList = libraryTracksPaneImplementation->LibraryTrackListViewElement();
    }

    ToggleSwitch startupToggle{nullptr};
    if (auto const diagnosticsSettingsCard =
            sources.diagnosticsSettingsCardRoot.try_as<winrt::Stereo2Spatial::ShellDiagnosticsSettingsCardView>())
    {
        auto const diagnosticsSettingsCardImplementation =
            winrt::get_self<winrt::Stereo2Spatial::implementation::ShellDiagnosticsSettingsCardView>(
                diagnosticsSettingsCard);
        startupToggle = diagnosticsSettingsCardImplementation->CollectStartupTracesToggleElement();
    }

    return {
        .operation = std::wstring(operation),
        .presetId =
            configurationDomainState
                ? configurationDomainState->themeCoordinator.PresetId()
                : std::wstring{},
        .palette =
            configurationDomainState
                ? configurationDomainState->themeCoordinator.ResolvedThemePalette()
                : AppThemePalette{},
        .section = currentSectionValue != nullptr ? *currentSectionValue : ShellViewSection::Library,
        .visibleTrackCount =
            catalogDomainState != nullptr ? catalogDomainState->libraryTracks.Size() : 0,
        .visibleQueueCount =
            catalogDomainState != nullptr ? catalogDomainState->libraryQueue.Size() : 0,
        .visibleHistoryCount =
            catalogDomainState != nullptr ? catalogDomainState->historyJobs.Size() : 0,
        .visualRoot = sources.visualRoot,
        .strongTextSample = strongSample,
        .mutedTextSample = mutedSample,
        .themePresetSelector = themePresetComboBox,
        .startupTraceToggle = startupToggle,
        .searchBox = sources.searchBox,
        .titleBar = sources.titleBar,
        .navigationView = sources.navigationView,
        .commandBar = sources.commandBar,
        .playbackSeekSlider = playbackSeekSlider,
        .playbackVolumeSlider = playbackVolumeSlider,
        .libraryList = libraryList,
        .queueList = queueList,
        .historyList = historyList,
    };
}
} // namespace Stereo2Spatial
