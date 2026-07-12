#include "Shell/Library/LibraryCommands.h"

#include <CppUnitTest.h>

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
winrt::Stereo2Spatial::LibraryTrackItem MakeLibraryTrackItem(
    int64_t const trackId,
    std::wstring_view const title)
{
    return winrt::make<winrt::Stereo2Spatial::implementation::LibraryTrackItem>(
        trackId,
        winrt::hstring{title},
        L"Artist | Album",
        L"48 kHz | 24-bit | 2 ch",
        L"Ready",
        L"Ready",
        LR"(E:\music\track.wav)",
        L"",
        L"",
        L"Queue",
        L"Artist",
        L"Album",
        false,
        false,
        true);
}

struct LibrarySelectionCommandHarness
{
    ::Stereo2Spatial::ShellLibrarySelectionCommandAdapter adapter;
    ::Stereo2Spatial::ShellViewSection currentSection = ::Stereo2Spatial::ShellViewSection::Library;
    ::Stereo2Spatial::ShellCatalogDomainState catalogDomainState;
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> sectionReadAccess =
        std::make_shared<::Stereo2Spatial::ShellSectionReadAccess>();
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> catalogReadAccess =
        std::make_shared<::Stereo2Spatial::ShellCatalogReadAccess>();
    std::wstring actionSummary;
    int registerViewChangedCount = 0;
    int unregisterViewChangedCount = 0;
    int maybeLoadMoreCount = 0;

    LibrarySelectionCommandHarness()
    {
        sectionReadAccess->Attach(&currentSection);
        catalogReadAccess->Attach(&catalogDomainState);

        adapter.AttachSectionReadAccess(sectionReadAccess);
        adapter.AttachCatalogReadAccess(catalogReadAccess);
        adapter.AttachSelectionInteractionContextFactory(
            [this]()
            {
                return ::Stereo2Spatial::ShellSelectionInteractionContext{
                    .raiseLibraryPropertyChanges = []() {},
                    .raisePlaybackPropertyChanges = []() {},
                    .raisePropertyChanged = [](std::wstring_view) {},
                    .updateActionSummary =
                        [this](std::wstring_view summary)
                    {
                        actionSummary = summary;
                    },
                    .saveString = [](std::wstring_view, std::wstring_view) {},
                    .pathTokensEqual =
                        [](std::wstring_view left, std::wstring_view right)
                    {
                        return left == right;
                    },
                };
            });
        adapter.AttachLibraryTrackViewportInteractionContextFactory(
            [this]()
            {
                return ::Stereo2Spatial::ShellListViewportInteractionContext{
                    .dispatcher = nullptr,
                    .queueThemeProbeOnContentLoaded = false,
                    .registerViewChanged =
                        [this](
                            winrt::Windows::Foundation::IInspectable const&,
                            std::function<void()> const&)
                    {
                        ++registerViewChangedCount;
                        return winrt::event_token{static_cast<int64_t>(registerViewChangedCount)};
                    },
                    .unregisterViewChanged =
                        [this](
                            winrt::Windows::Foundation::IInspectable const&,
                            winrt::event_token const&)
                    {
                        ++unregisterViewChangedCount;
                    },
                    .maybeLoadMore =
                        [this]()
                    {
                        ++maybeLoadMoreCount;
                    },
                    .queueThemeVisualProbe = []() {},
                };
            });
        adapter.AttachLoadLibraryTracksViewportHandler(
            [this](
                ::Stereo2Spatial::ShellListViewportInteractionContext const& context,
                winrt::Windows::Foundation::IInspectable const& viewport)
            {
                ::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
                    catalogDomainState.viewportInteractionState.libraryTracks,
                    context,
                    viewport);
            });
        adapter.AttachUnloadLibraryTracksViewportHandler(
            [this](::Stereo2Spatial::ShellListViewportInteractionContext const& context)
            {
                ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
                    catalogDomainState.viewportInteractionState.libraryTracks,
                    context);
            });
        adapter.AttachApplyLibraryTrackSelectionChangedHandler(
            [this](
                ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
                winrt::Windows::Foundation::IInspectable const& selectedItem,
                winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
                winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
            {
                ::Stereo2Spatial::ExecuteLibraryTrackSelectionChangedInteraction(
                    context,
                    catalogDomainState.selectedLibraryTrack,
                    catalogDomainState.selectedLibraryTrackId,
                    catalogDomainState.selectedLibraryTrackIds,
                    selectedItem,
                    addedItems,
                    selectedItems,
                    true);
            });
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadAndUnloadLibraryViewportUseExplicitHandlers)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(LibraryTrackSelectionChangeRequiresLibrarySectionAndMutatesSelectionState)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(LoadAndUnloadLibraryViewportUseExplicitHandlers){
                                    LibrarySelectionCommandHarness harness;
auto const viewport = winrt::box_value(7);

harness.adapter.LoadLibraryTracksViewport(viewport);

Assert::IsTrue(harness.catalogDomainState.viewportInteractionState.libraryTracks.viewChangedRegistered);
Assert::AreEqual(1, harness.registerViewChangedCount);
Assert::AreEqual(1, harness.maybeLoadMoreCount);

harness.adapter.UnloadLibraryTracksViewport();

Assert::IsFalse(harness.catalogDomainState.viewportInteractionState.libraryTracks.viewChangedRegistered);
Assert::AreEqual(1, harness.unregisterViewChangedCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LibraryTrackSelectionChangeRequiresLibrarySectionAndMutatesSelectionState)
{
    LibrarySelectionCommandHarness harness;
    auto const selectedItems = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
    auto const addedItems = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
    auto const atlas = MakeLibraryTrackItem(7, L"Atlas");

    Assert::AreEqual(
        L"QueueLibraryTrackSettingsButton_7",
        atlas.QueueSettingsAutomationId().c_str());
    Assert::AreEqual(
        L"Generation settings for Atlas",
        atlas.QueueSettingsAutomationName().c_str());

    selectedItems.Append(atlas);
    addedItems.Append(atlas);

    harness.currentSection = ::Stereo2Spatial::ShellViewSection::Settings;
    harness.adapter.ApplyLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable{nullptr},
        addedItems,
        selectedItems);

    Assert::AreEqual(int64_t{0}, harness.catalogDomainState.selectedLibraryTrackId);
    Assert::AreEqual(size_t{0}, harness.catalogDomainState.selectedLibraryTrackIds.size());

    harness.currentSection = ::Stereo2Spatial::ShellViewSection::Library;
    harness.adapter.ApplyLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable{nullptr},
        addedItems,
        selectedItems);

    Assert::AreEqual(int64_t{7}, harness.catalogDomainState.selectedLibraryTrackId);
    Assert::AreEqual(size_t{1}, harness.catalogDomainState.selectedLibraryTrackIds.size());
    Assert::AreEqual(int64_t{7}, harness.catalogDomainState.selectedLibraryTrackIds.front());
    Assert::AreEqual(L"Selected library track: Atlas.", harness.actionSummary.c_str());
}
}
;
}
