#include "Shell/Library/LibraryInteractionHandlers.h"

#include <CppUnitTest.h>

#include <exception>
#include <functional>
#include <stdexcept>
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

struct LibraryInteractionHarness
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

    [[nodiscard]] ::Stereo2Spatial::ShellLibraryInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellLibraryInteractionContext{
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
TEST_CLASS(ShellLibraryInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteSelectAllLibraryTracksInteractionLoadsLibraryWhenSearchIsInactive)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteSelectAllLibraryTracksInteractionSkipsFullLoadDuringSearch)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteSelectAllLibraryTracksInteractionReportsUnexpectedFailure)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(LibraryInteractionsDispatchQueueAndMaintenanceCommands)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(LibraryInteractionsRejectMissingMaintenanceTargets)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(ExecuteSelectAllLibraryTracksInteractionLoadsLibraryWhenSearchIsInactive){
                                                                        LibraryInteractionHarness harness;
harness.latestLibraryTrackTotalCount = 24;
harness.totalProjectedLibraryTrackCount = 11;

RunAsyncAction(
    [&]()
    {
        return ::Stereo2Spatial::ExecuteSelectAllLibraryTracksInteractionAsync(
            harness.BuildContext());
    });

Assert::AreEqual(1, harness.ensureLibraryTracksLoadedCount);
Assert::AreEqual(uint32_t{24}, harness.ensuredLibraryTrackCount);
Assert::AreEqual(1, harness.ensureLibraryTrackVisibleCount);
Assert::AreEqual(uint32_t{11}, harness.ensuredVisibleTrackCount);
Assert::AreEqual(1, harness.selectAllVisibleLibraryTracksCount);
Assert::AreEqual(
    L"Selected every visible library track.",
    harness.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteSelectAllLibraryTracksInteractionSkipsFullLoadDuringSearch)
{
    LibraryInteractionHarness harness;
    harness.searchActive = true;
    harness.totalProjectedLibraryTrackCount = 5;

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteSelectAllLibraryTracksInteractionAsync(
                harness.BuildContext());
        });

    Assert::AreEqual(0, harness.ensureLibraryTracksLoadedCount);
    Assert::AreEqual(1, harness.ensureLibraryTrackVisibleCount);
    Assert::AreEqual(uint32_t{5}, harness.ensuredVisibleTrackCount);
    Assert::AreEqual(1, harness.selectAllVisibleLibraryTracksCount);
}

TEST_METHOD(ExecuteSelectAllLibraryTracksInteractionReportsUnexpectedFailure)
{
    LibraryInteractionHarness harness;
    auto context = harness.BuildContext();
    context.ensureLibraryTracksLoadedAsync =
        [](uint32_t)
    {
        return ImmediateAsync(
            []()
            {
                throw std::runtime_error("selection failed");
            });
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteSelectAllLibraryTracksInteractionAsync(context);
        });

    Assert::IsTrue(harness.unexpectedFailure != nullptr);
    Assert::AreEqual(
        L"library.select_all_async",
        harness.unexpectedFailureEventName.c_str());
    Assert::AreEqual(
        L"Selecting all visible library tracks failed unexpectedly.",
        harness.unexpectedFailureMessage.c_str());
    Assert::AreEqual(
        L"Couldn't select every visible library track.",
        harness.unexpectedFailureUserSummary.c_str());
}

TEST_METHOD(LibraryInteractionsDispatchQueueAndMaintenanceCommands)
{
    LibraryInteractionHarness harness;
    auto const context = harness.BuildContext();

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

TEST_METHOD(LibraryInteractionsRejectMissingMaintenanceTargets)
{
    LibraryInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteRemoveLibraryRootInteraction(context, std::nullopt);
    Assert::AreEqual(
        L"The selected library folder could not be resolved.",
        harness.actionSummary.c_str());
    Assert::IsTrue(harness.removedRootPath.empty());

    harness.actionSummary.clear();
    ::Stereo2Spatial::ExecuteRemoveHistoryJobInteraction(context, std::nullopt);
    Assert::AreEqual(
        L"The selected history item could not be resolved.",
        harness.actionSummary.c_str());
    Assert::AreEqual(int64_t{-1}, harness.removedHistoryJobId);
}
}
;
}
