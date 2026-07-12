#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <cwctype>
#include <optional>
#include <string>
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

winrt::Stereo2Spatial::ModelInventoryItem MakeModelInventoryItem(
    std::wstring_view const title,
    std::wstring_view const pathText)
{
    return winrt::make<winrt::Stereo2Spatial::implementation::ModelInventoryItem>(
        winrt::hstring{title},
        L"Recommended",
        L"Ready",
        winrt::hstring{pathText},
        L"Ready");
}

template <typename TItem>
winrt::Windows::Foundation::Collections::IObservableVector<TItem> MakeObservableVector()
{
    return winrt::single_threaded_observable_vector<TItem>();
}

std::wstring NormalizeToken(std::wstring_view value)
{
    std::wstring normalized(value);
    std::replace(normalized.begin(), normalized.end(), L'/', L'\\');
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t const character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

struct SelectionInteractionHarness
{
    int libraryPropertyRaiseCount = 0;
    int playbackPropertyRaiseCount = 0;
    int projectionRefreshCount = 0;
    std::vector<std::wstring> raisedPropertyNames;
    std::vector<std::pair<std::wstring, std::wstring>> savedStrings;
    std::wstring actionSummary;

    [[nodiscard]] ::Stereo2Spatial::ShellSelectionInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellSelectionInteractionContext{
            .raiseLibraryPropertyChanges =
                [this]()
            {
                ++libraryPropertyRaiseCount;
            },
            .raisePlaybackPropertyChanges =
                [this]()
            {
                ++playbackPropertyRaiseCount;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyNames.emplace_back(propertyName);
            },
            .updateActionSummary =
                [this](std::wstring_view const summary)
            {
                actionSummary.assign(summary);
            },
            .saveString =
                [this](std::wstring_view const key, std::wstring_view const value)
            {
                savedStrings.emplace_back(std::wstring(key), std::wstring(value));
            },
            .queueProjectionRefresh =
                [this]()
            {
                ++projectionRefreshCount;
            },
            .pathTokensEqual =
                [](std::wstring_view const left, std::wstring_view const right)
            {
                return NormalizeToken(left) == NormalizeToken(right);
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSelectionInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SyncSelectedLibraryTrackIdsDeduplicatesAndOnlyRaisesOnChange)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteSelectedLibraryTrackInteractionRaisesPlaybackAndActionSummary)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteLibraryTrackSelectionChangedInteractionPromotesSelectionSemantics)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteClearSelectedLibraryTrackInteractionClearsSelectionState)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRestoreSelectedLibraryTrackInteractionRestoresWithoutLibraryFanout)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteSelectedModelInteractionPersistsAndRaisesProjectedProperties)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(SyncSelectedLibraryTrackIdsDeduplicatesAndOnlyRaisesOnChange){
                                                                                    SelectionInteractionHarness harness;
std::vector<int64_t> selectedTrackIds;
auto const selectedItems = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
auto const atlas = MakeLibraryTrackItem(7, L"Atlas");
auto const borealis = MakeLibraryTrackItem(9, L"Borealis");

selectedItems.Append(atlas);
selectedItems.Append(borealis);
selectedItems.Append(atlas);

auto changed = ::Stereo2Spatial::SyncSelectedLibraryTrackIdsFromItems(
    harness.BuildContext(),
    selectedTrackIds,
    selectedItems);

Assert::IsTrue(changed);
Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
Assert::AreEqual(size_t{2}, selectedTrackIds.size());
Assert::AreEqual(int64_t{7}, selectedTrackIds[0]);
Assert::AreEqual(int64_t{9}, selectedTrackIds[1]);

changed = ::Stereo2Spatial::SyncSelectedLibraryTrackIdsFromItems(
    harness.BuildContext(),
    selectedTrackIds,
    selectedItems);

Assert::IsFalse(changed);
Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteSelectedLibraryTrackInteractionRaisesPlaybackAndActionSummary)
{
    SelectionInteractionHarness harness;
    winrt::Stereo2Spatial::LibraryTrackItem selectedTrack{nullptr};
    int64_t selectedTrackId = 0;
    auto const atlas = MakeLibraryTrackItem(41, L"Atlas");

    auto changed = ::Stereo2Spatial::ExecuteSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        atlas,
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);
    Assert::AreEqual(int64_t{41}, selectedTrackId);
    Assert::AreEqual(L"Selected library track: Atlas.", harness.actionSummary.c_str());

    changed = ::Stereo2Spatial::ExecuteSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        atlas,
        true);

    Assert::IsFalse(changed);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);

    changed = ::Stereo2Spatial::ExecuteSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        winrt::Windows::Foundation::IInspectable{nullptr},
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(2, harness.playbackPropertyRaiseCount);
    Assert::AreEqual(int64_t{0}, selectedTrackId);
    Assert::AreEqual(L"Cleared the library track selection.", harness.actionSummary.c_str());
}

TEST_METHOD(ExecuteLibraryTrackSelectionChangedInteractionPromotesSelectionSemantics)
{
    SelectionInteractionHarness harness;
    winrt::Stereo2Spatial::LibraryTrackItem selectedTrack{nullptr};
    int64_t selectedTrackId = 0;
    std::vector<int64_t> selectedTrackIds;
    auto const selectedItems = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
    auto const addedItems = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
    auto const atlas = MakeLibraryTrackItem(7, L"Atlas");
    auto const borealis = MakeLibraryTrackItem(9, L"Borealis");

    selectedItems.Append(atlas);
    selectedItems.Append(borealis);
    selectedItems.Append(atlas);
    addedItems.Append(borealis);

    auto const changed = ::Stereo2Spatial::ExecuteLibraryTrackSelectionChangedInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        selectedTrackIds,
        winrt::Windows::Foundation::IInspectable{nullptr},
        addedItems,
        selectedItems,
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);
    Assert::AreEqual(size_t{2}, selectedTrackIds.size());
    Assert::AreEqual(int64_t{7}, selectedTrackIds[0]);
    Assert::AreEqual(int64_t{9}, selectedTrackIds[1]);
    Assert::AreEqual(int64_t{9}, selectedTrackId);
    Assert::AreEqual(L"Selected library track: Borealis.", harness.actionSummary.c_str());
}

TEST_METHOD(ExecuteClearSelectedLibraryTrackInteractionClearsSelectionState)
{
    SelectionInteractionHarness harness;
    auto selectedTrack = MakeLibraryTrackItem(17, L"Atlas");
    int64_t selectedTrackId = 17;
    std::vector<int64_t> selectedTrackIds{17, 19};

    auto changed = ::Stereo2Spatial::ExecuteClearSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        selectedTrackIds,
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);
    Assert::IsTrue(selectedTrackIds.empty());
    Assert::IsFalse(static_cast<bool>(selectedTrack));
    Assert::AreEqual(int64_t{0}, selectedTrackId);
    Assert::AreEqual(L"Cleared the library track selection.", harness.actionSummary.c_str());

    changed = ::Stereo2Spatial::ExecuteClearSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        selectedTrackIds,
        true);

    Assert::IsFalse(changed);
    Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);
}

TEST_METHOD(ExecuteRestoreSelectedLibraryTrackInteractionRestoresWithoutLibraryFanout)
{
    SelectionInteractionHarness harness;
    winrt::Stereo2Spatial::LibraryTrackItem selectedTrack{nullptr};
    int64_t selectedTrackId = 0;
    std::vector<int64_t> selectedTrackIds;
    auto const libraryTracks = MakeObservableVector<winrt::Stereo2Spatial::LibraryTrackItem>();
    auto const atlas = MakeLibraryTrackItem(31, L"Atlas");
    auto const borealis = MakeLibraryTrackItem(37, L"Borealis");

    libraryTracks.Append(atlas);
    libraryTracks.Append(borealis);

    auto const changed = ::Stereo2Spatial::ExecuteRestoreSelectedLibraryTrackInteraction(
        harness.BuildContext(),
        selectedTrack,
        selectedTrackId,
        selectedTrackIds,
        libraryTracks,
        std::optional<uint32_t>{1},
        std::vector<int64_t>{31, 37});

    Assert::IsTrue(changed);
    Assert::AreEqual(0, harness.libraryPropertyRaiseCount);
    Assert::AreEqual(1, harness.playbackPropertyRaiseCount);
    Assert::AreEqual(size_t{2}, selectedTrackIds.size());
    Assert::AreEqual(int64_t{37}, selectedTrackId);
    auto const restoredTitle = std::wstring(selectedTrack.Title());
    Assert::AreEqual(L"Borealis", restoredTitle.c_str());
    Assert::AreEqual(L"", harness.actionSummary.c_str());
}

TEST_METHOD(ExecuteSelectedModelInteractionPersistsAndRaisesProjectedProperties)
{
    SelectionInteractionHarness harness;
    winrt::Stereo2Spatial::ModelInventoryItem selectedModel{nullptr};
    std::wstring selectedModelPath;
    auto const recommended = MakeModelInventoryItem(
        L"Recommended bundle",
        LR"(E:\Models\Recommended)");

    auto changed = ::Stereo2Spatial::ExecuteSelectedModelInteraction(
        harness.BuildContext(),
        selectedModel,
        selectedModelPath,
        recommended,
        true,
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(
        LR"(E:\Models\Recommended)",
        selectedModelPath.c_str());
    Assert::AreEqual(size_t{1}, harness.savedStrings.size());
    Assert::AreEqual(1, harness.projectionRefreshCount);
    Assert::AreEqual(L"selected_model_path", harness.savedStrings[0].first.c_str());
    auto const selectedModelTitle = std::wstring(recommended.Title());
    Assert::AreEqual(L"Recommended bundle", selectedModelTitle.c_str());
    Assert::AreEqual(L"Selected model: Recommended bundle.", harness.actionSummary.c_str());
    Assert::AreEqual(size_t{16}, harness.raisedPropertyNames.size());
    Assert::AreEqual(L"SelectedModel", harness.raisedPropertyNames[0].c_str());
    Assert::AreEqual(L"SelectedModelSummary", harness.raisedPropertyNames[1].c_str());
    Assert::AreEqual(L"IsGenerationMixStyleAvailable", harness.raisedPropertyNames[2].c_str());
    Assert::AreEqual(L"IsGenerationMixStyleConditioned", harness.raisedPropertyNames[3].c_str());
    Assert::AreEqual(L"GenerationMixStylePresetSelectionIndex", harness.raisedPropertyNames[4].c_str());
    Assert::AreEqual(L"GenerationMixStyleControls", harness.raisedPropertyNames[5].c_str());
    Assert::AreEqual(L"GenerationMixStyleAvailabilitySummary", harness.raisedPropertyNames[6].c_str());
    Assert::AreEqual(L"GenerationMixStyleDescription", harness.raisedPropertyNames[7].c_str());
    Assert::AreEqual(L"CanToggleSelectedModelResidency", harness.raisedPropertyNames[8].c_str());
    Assert::AreEqual(L"ModelResidencyButtonLabel", harness.raisedPropertyNames[9].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedPropertyNames[10].c_str());
    Assert::AreEqual(L"LibrarySelectionSummary", harness.raisedPropertyNames[11].c_str());
    Assert::AreEqual(L"CanQueueSelectedLibraryTracks", harness.raisedPropertyNames[12].c_str());
    Assert::AreEqual(L"IsHrtfAvailableForSelectedModel", harness.raisedPropertyNames[13].c_str());
    Assert::AreEqual(L"IsDirectBinauralModelSelected", harness.raisedPropertyNames[14].c_str());
    Assert::AreEqual(L"DirectBinauralHrtfSummary", harness.raisedPropertyNames[15].c_str());

    changed = ::Stereo2Spatial::ExecuteSelectedModelInteraction(
        harness.BuildContext(),
        selectedModel,
        selectedModelPath,
        recommended,
        true,
        true);

    Assert::IsFalse(changed);
    Assert::AreEqual(size_t{1}, harness.savedStrings.size());
    Assert::AreEqual(1, harness.projectionRefreshCount);

    changed = ::Stereo2Spatial::ExecuteSelectedModelInteraction(
        harness.BuildContext(),
        selectedModel,
        selectedModelPath,
        winrt::Windows::Foundation::IInspectable{nullptr},
        true,
        true);

    Assert::IsTrue(changed);
    Assert::AreEqual(L"", selectedModelPath.c_str());
    Assert::AreEqual(size_t{2}, harness.savedStrings.size());
    Assert::AreEqual(2, harness.projectionRefreshCount);
    Assert::AreEqual(L"Cleared the model selection.", harness.actionSummary.c_str());
}
}
;
}
