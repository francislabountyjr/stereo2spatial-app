#include "Shell/Library/LibraryInteractionRuntimeFactory.h"

#include <CppUnitTest.h>

#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;
using namespace Windows::Foundation;

namespace
{
IAsyncAction ImmediateAsync(std::function<void()> work)
{
    work();
    co_return;
}

template <typename TFactory>
void RunAsyncAction(TFactory&& factory)
{
    std::exception_ptr failure;
    std::thread worker(
        [&failure, factory = std::forward<TFactory>(factory)]() mutable
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                factory().get();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        });
    worker.join();
    if (failure != nullptr)
    {
        std::rethrow_exception(failure);
    }
}

struct LibraryInteractionRuntimeHarness
{
    bool hasLibraryTracks = true;
    bool searchActive = false;
    size_t latestLibraryTrackTotalCount = 0;
    size_t totalProjectedLibraryTrackCount = 0;
    int ensureLibraryTracksLoadedCount = 0;
    uint32_t ensuredLibraryTrackCount = 0;
    int ensureLibraryTrackVisibleCount = 0;
    uint32_t ensuredVisibleTrackCount = 0;
    int selectAllVisibleLibraryTracksCount = 0;
    ::Stereo2Spatial::ShellLibraryTrackBulkSelectionResult selectAllVisibleLibraryTracksResult{
        .selectionApplied = true,
        .selectedCount = 3,
    };
    int clearLibraryTrackSelectionCount = 0;
    int64_t queuedTrackId = -1;
    int64_t queuedOverrideTrackId = -1;
    std::wstring removedRootPath;
    std::wstring removedRootDisplayName;
    int queueSelectedLibraryTracksCount = 0;
    int queueSelectedLibraryTracksWithOverridesCount = 0;
    bool deleteSelectedSpatialArtifacts = false;
    bool deleteSelectedBinauralArtifacts = false;
    int64_t modifiedQueueJobId = -1;
    std::optional<::Stereo2Spatial::ShellLibraryQueueMutationAction> modifiedQueueJobAction;
    int64_t removedHistoryJobId = -1;
    std::wstring removedHistoryTitle;
    int clearHistoryCount = 0;
    std::wstring actionSummary;
    std::exception_ptr unexpectedFailure;
    std::wstring unexpectedFailureEventName;
    std::wstring unexpectedFailureMessage;
    std::wstring unexpectedFailureUserSummary;

    [[nodiscard]] ::Stereo2Spatial::ShellLibraryInteractionRuntimeServices BuildServices()
    {
        return ::Stereo2Spatial::ShellLibraryInteractionRuntimeServices{
            .hasLibraryTracks =
                [this]()
            {
                return hasLibraryTracks;
            },
            .librarySearchActive =
                [this]()
            {
                return searchActive;
            },
            .latestLibraryTrackTotalCount =
                [this]()
            {
                return latestLibraryTrackTotalCount;
            },
            .totalProjectedLibraryTrackCount =
                [this]()
            {
                return totalProjectedLibraryTrackCount;
            },
            .ensureLibraryTracksLoadedAsync =
                [this](uint32_t const desiredCount)
            {
                return ImmediateAsync(
                    [this, desiredCount]()
                    {
                        ++ensureLibraryTracksLoadedCount;
                        ensuredLibraryTrackCount = desiredCount;
                    });
            },
            .ensureLibraryTrackVisibleCount =
                [this](uint32_t const desiredCount)
            {
                ++ensureLibraryTrackVisibleCount;
                ensuredVisibleTrackCount = desiredCount;
            },
            .selectAllVisibleLibraryTracks =
                [this]()
            {
                ++selectAllVisibleLibraryTracksCount;
                return selectAllVisibleLibraryTracksResult;
            },
            .clearLibraryTrackSelection =
                [this]()
            {
                ++clearLibraryTrackSelectionCount;
            },
            .queueLibraryTrackGeneration =
                [this](int64_t const trackId)
            {
                queuedTrackId = trackId;
            },
            .queueLibraryTrackGenerationWithOverrides =
                [this](int64_t const trackId)
            {
                return ImmediateAsync(
                    [this, trackId]()
                    {
                        queuedOverrideTrackId = trackId;
                    });
            },
            .removeLibraryRoot =
                [this](std::wstring rootPath, std::wstring displayName)
            {
                removedRootPath = std::move(rootPath);
                removedRootDisplayName = std::move(displayName);
            },
            .queueSelectedLibraryTracks =
                [this]()
            {
                ++queueSelectedLibraryTracksCount;
            },
            .queueSelectedLibraryTracksWithOverrides =
                [this]()
            {
                return ImmediateAsync(
                    [this]()
                    {
                        ++queueSelectedLibraryTracksWithOverridesCount;
                    });
            },
            .deleteSelectedLibraryArtifacts =
                [this](bool const deleteSpatial, bool const deleteBinaural)
            {
                deleteSelectedSpatialArtifacts = deleteSpatial;
                deleteSelectedBinauralArtifacts = deleteBinaural;
            },
            .modifyLibraryQueueJob =
                [this](
                    int64_t const queueJobId,
                    ::Stereo2Spatial::ShellLibraryQueueMutationAction const action)
            {
                modifiedQueueJobId = queueJobId;
                modifiedQueueJobAction = action;
            },
            .removeHistoryJob =
                [this](int64_t const historyJobId, std::wstring title)
            {
                removedHistoryJobId = historyJobId;
                removedHistoryTitle = std::move(title);
            },
            .clearHistory =
                [this]()
            {
                ++clearHistoryCount;
            },
            .updateActionSummary =
                [this](hstring const& summary)
            {
                actionSummary = summary.c_str();
            },
            .reportUnexpectedAsyncFailure =
                [this](
                    std::exception_ptr const& error,
                    std::wstring_view const diagnosticsEventName,
                    std::wstring_view const diagnosticsMessage,
                    std::wstring_view const userSummary)
            {
                unexpectedFailure = error;
                unexpectedFailureEventName = diagnosticsEventName;
                unexpectedFailureMessage = diagnosticsMessage;
                unexpectedFailureUserSummary = userSummary;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryInteractionRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellLibraryInteractionContextBuildsLiveSelectionState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellLibraryInteractionContextDispatchesLibraryAndHistoryMutations)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(BuildShellLibraryInteractionContextBuildsLiveSelectionState){
                                    LibraryInteractionRuntimeHarness harness;
harness.latestLibraryTrackTotalCount = 24;
harness.totalProjectedLibraryTrackCount = 11;

auto const context = ::Stereo2Spatial::BuildShellLibraryInteractionContext(
    harness.BuildServices());

Assert::IsTrue(context.hasLibraryTracks());
Assert::IsFalse(context.librarySearchActive());
harness.searchActive = true;
Assert::IsTrue(context.librarySearchActive());

RunAsyncAction(
    [&]()
    {
        return ::Stereo2Spatial::ExecuteSelectAllLibraryTracksInteractionAsync(
            context);
    });

Assert::AreEqual(0, harness.ensureLibraryTracksLoadedCount);
Assert::AreEqual(1, harness.ensureLibraryTrackVisibleCount);
Assert::AreEqual(uint32_t{11}, harness.ensuredVisibleTrackCount);
Assert::AreEqual(1, harness.selectAllVisibleLibraryTracksCount);
Assert::AreEqual(
    L"Selected every visible library track.",
    harness.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellLibraryInteractionContextDispatchesLibraryAndHistoryMutations)
{
    LibraryInteractionRuntimeHarness harness;
    auto const context = ::Stereo2Spatial::BuildShellLibraryInteractionContext(
        harness.BuildServices());

    ::Stereo2Spatial::ExecuteClearLibraryTrackSelectionInteraction(context);
    ::Stereo2Spatial::ExecuteQueueLibraryTrackInteraction(context, 41);
    ::Stereo2Spatial::ExecuteQueueSelectedLibraryTracksInteraction(context);
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteQueueLibraryTrackWithGenerationSettingsInteractionAsync(
                context,
                42);
        });
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteQueueSelectedLibraryTracksWithGenerationSettingsInteractionAsync(
                context);
        });
    ::Stereo2Spatial::ExecuteDeleteSelectedSpatialArtifactsInteraction(context);
    Assert::IsTrue(harness.deleteSelectedSpatialArtifacts);
    Assert::IsFalse(harness.deleteSelectedBinauralArtifacts);
    ::Stereo2Spatial::ExecuteDeleteSelectedBinauralArtifactsInteraction(context);
    ::Stereo2Spatial::ExecuteModifyLibraryQueueJobInteraction(
        context,
        9,
        ::Stereo2Spatial::ShellLibraryQueueMutationAction::Retry);
    ::Stereo2Spatial::ExecuteRemoveLibraryRootInteraction(
        context,
        ::Stereo2Spatial::ShellLibraryRootActionTarget{
            .rootPath = LR"(E:\library)",
            .displayName = L"library",
        });
    ::Stereo2Spatial::ExecuteRemoveHistoryJobInteraction(
        context,
        ::Stereo2Spatial::ShellHistoryJobActionTarget{
            .historyJobId = 17,
            .title = L"Pulse",
        });
    ::Stereo2Spatial::ExecuteClearHistoryInteraction(context);

    Assert::AreEqual(1, harness.clearLibraryTrackSelectionCount);
    Assert::AreEqual(
        L"Cleared the library bulk selection.",
        harness.actionSummary.c_str());
    Assert::AreEqual(int64_t{41}, harness.queuedTrackId);
    Assert::AreEqual(int64_t{42}, harness.queuedOverrideTrackId);
    Assert::AreEqual(1, harness.queueSelectedLibraryTracksCount);
    Assert::AreEqual(1, harness.queueSelectedLibraryTracksWithOverridesCount);
    Assert::IsFalse(harness.deleteSelectedSpatialArtifacts);
    Assert::IsTrue(harness.deleteSelectedBinauralArtifacts);
    Assert::AreEqual(int64_t{9}, harness.modifiedQueueJobId);
    Assert::IsTrue(harness.modifiedQueueJobAction.has_value());
    Assert::AreEqual(
        static_cast<int>(::Stereo2Spatial::ShellLibraryQueueMutationAction::Retry),
        static_cast<int>(*harness.modifiedQueueJobAction));
    Assert::AreEqual(LR"(E:\library)", harness.removedRootPath.c_str());
    Assert::AreEqual(L"library", harness.removedRootDisplayName.c_str());
    Assert::AreEqual(int64_t{17}, harness.removedHistoryJobId);
    Assert::AreEqual(L"Pulse", harness.removedHistoryTitle.c_str());
    Assert::AreEqual(1, harness.clearHistoryCount);
}
}
;
}
