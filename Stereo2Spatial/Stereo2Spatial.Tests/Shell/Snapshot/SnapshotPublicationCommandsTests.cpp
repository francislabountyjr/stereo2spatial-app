#include "Shell/Snapshot/SnapshotPublicationCommands.h"

#include <CppUnitTest.h>

#include <optional>
#include <string_view>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
::Stereo2Spatial::ShellSelectionRestoreCommandContext BuildSelectionRestoreContext()
{
    ::Stereo2Spatial::ShellSelectionRestoreCommandContext context;
    context.visibleLibraryTrackIds =
        []()
    {
        return std::vector<int64_t>{};
    };
    context.selectedLibraryTrackIds =
        []()
    {
        return std::vector<int64_t>{};
    };
    context.selectedLibraryTrackId =
        []()
    {
        return static_cast<int64_t>(0);
    };
    context.visibleModelPaths =
        []()
    {
        return std::vector<std::wstring>{};
    };
    context.selectedModelPath =
        []()
    {
        return std::wstring{};
    };
    context.pathMatches =
        [](std::wstring_view const left, std::wstring_view const right)
    {
        return left == right;
    };
    context.applyLibraryTrackSelection =
        [](std::optional<uint32_t>, std::vector<uint32_t>, std::vector<int64_t>) {};
    context.applyModelSelection =
        [](std::optional<uint32_t>) {};
    return context;
}

::Stereo2Spatial::ShellSnapshotPublicationCommandContext BuildPublicationContext(
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState& operationState,
    ::Stereo2Spatial::ShellSnapshotState& snapshotState)
{
    ::Stereo2Spatial::ShellSnapshotPublicationCommandContext context{
        operationState,
        snapshotState,
    };
    context.reconcileLibraryRootsView =
        [](std::vector<::Stereo2Spatial::LibraryRootSnapshot> const&) {};
    context.reconcileLibraryTracksView =
        [](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&) {};
    context.reconcileLibraryQueueView =
        [](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const&) {};
    context.reconcileHistoryJobsView =
        [](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const&) {};
    context.reconcileModelInventoryView =
        [](std::vector<::Stereo2Spatial::ModelInventorySnapshot> const&) {};
    context.restoreSelectionsFromSnapshot =
        []() {};
    context.raisePropertyChanged =
        [](std::wstring_view) {};
    context.raiseSnapshotPropertyChanges =
        []() {};
    context.raiseProjectionPropertyChanges =
        []() {};
    context.raiseLibraryPropertyChanges =
        []() {};
    context.raisePlaybackPropertyChanges =
        []() {};
    context.raiseGenerationPropertyChanges =
        []() {};
    context.scheduleLibraryTrackContinuation =
        []() {};
    context.scheduleHistoryContinuation =
        []() {};
    return context;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotPublicationCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRestoreSelectionsFromSnapshotAppliesVisibleSelections)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteApplySnapshotPublicationPlanRaisesTargetedProjectionState)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecutePublishSnapshotCommandReconcilesProjectedCollectionsAndAppliesStablePlan)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecutePublishSnapshotCommandRestoresApplyingStateWhenReconcileThrows)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(ExecuteRestoreSelectionsFromSnapshotAppliesVisibleSelections){
                                                            std::optional<uint32_t> primaryLibraryTrackIndex;
std::vector<uint32_t> selectedLibraryTrackIndices;
std::vector<int64_t> selectedLibraryTrackIds;
std::optional<uint32_t> selectedModelIndex;

auto context = BuildSelectionRestoreContext();
context.visibleLibraryTrackIds =
    []()
{
    return std::vector<int64_t>{10, 20, 30};
};
context.selectedLibraryTrackIds =
    []()
{
    return std::vector<int64_t>{30};
};
context.selectedLibraryTrackId =
    []()
{
    return static_cast<int64_t>(20);
};
context.visibleModelPaths =
    []()
{
    return std::vector<std::wstring>{L"model-a", L"model-b"};
};
context.selectedModelPath =
    []()
{
    return std::wstring(L"model-b");
};
context.applyLibraryTrackSelection =
    [&](
        std::optional<uint32_t> const primaryIndex,
        std::vector<uint32_t> indices,
        std::vector<int64_t> ids)
{
    primaryLibraryTrackIndex = primaryIndex;
    selectedLibraryTrackIndices = std::move(indices);
    selectedLibraryTrackIds = std::move(ids);
};
context.applyModelSelection =
    [&](std::optional<uint32_t> const modelIndex)
{
    selectedModelIndex = modelIndex;
};

::Stereo2Spatial::ExecuteRestoreSelectionsFromSnapshot(context);

Assert::IsTrue(primaryLibraryTrackIndex.has_value());
Assert::AreEqual(static_cast<uint32_t>(1), *primaryLibraryTrackIndex);
Assert::AreEqual(2, static_cast<int>(selectedLibraryTrackIndices.size()));
Assert::AreEqual(static_cast<uint32_t>(2), selectedLibraryTrackIndices[0]);
Assert::AreEqual(static_cast<uint32_t>(1), selectedLibraryTrackIndices[1]);
Assert::AreEqual(2, static_cast<int>(selectedLibraryTrackIds.size()));
Assert::AreEqual(static_cast<int64_t>(30), selectedLibraryTrackIds[0]);
Assert::AreEqual(static_cast<int64_t>(20), selectedLibraryTrackIds[1]);
Assert::IsTrue(selectedModelIndex.has_value());
Assert::AreEqual(static_cast<uint32_t>(1), *selectedModelIndex);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteApplySnapshotPublicationPlanRaisesTargetedProjectionState)
{
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState operationState;
    ::Stereo2Spatial::ShellSnapshotState snapshotState;
    std::vector<std::wstring> raisedProperties;
    int libraryRaiseCount = 0;
    int playbackRaiseCount = 0;
    int generationRaiseCount = 0;
    bool scheduledLibraryContinuation = false;
    bool scheduledHistoryContinuation = false;

    auto context = BuildPublicationContext(operationState, snapshotState);
    context.raisePropertyChanged =
        [&raisedProperties](std::wstring_view const propertyName)
    {
        raisedProperties.emplace_back(propertyName);
    };
    context.raiseLibraryPropertyChanges =
        [&]()
    {
        ++libraryRaiseCount;
    };
    context.raisePlaybackPropertyChanges =
        [&]()
    {
        ++playbackRaiseCount;
    };
    context.raiseGenerationPropertyChanges =
        [&]()
    {
        ++generationRaiseCount;
    };
    context.scheduleLibraryTrackContinuation =
        [&]()
    {
        scheduledLibraryContinuation = true;
    };
    context.scheduleHistoryContinuation =
        [&]()
    {
        scheduledHistoryContinuation = true;
    };

    ::Stereo2Spatial::ExecuteApplySnapshotPublicationPlan(
        context,
        ::Stereo2Spatial::ShellSnapshotPublicationPlan{
            .raiseLibraryTrackCollectionProperty = true,
            .raiseLibraryTrackStateProperties = true,
            .raiseLibraryQueueCollectionProperty = true,
            .raiseLibraryQueueStateProperties = true,
            .raiseHistoryCollectionProperty = true,
            .raiseHistoryStateProperties = true,
            .raiseLibraryPropertyChanges = true,
            .raisePlaybackPropertyChanges = true,
            .raiseGenerationPropertyChanges = true,
            .scheduleLibraryTrackContinuation = true,
            .scheduleHistoryContinuation = true,
        });

    Assert::AreEqual(9, static_cast<int>(raisedProperties.size()));
    Assert::AreEqual(L"LibraryTracks", raisedProperties[0].c_str());
    Assert::AreEqual(L"HasLibraryTracks", raisedProperties[1].c_str());
    Assert::AreEqual(L"IsLibraryEmpty", raisedProperties[2].c_str());
    Assert::AreEqual(L"LibraryQueue", raisedProperties[3].c_str());
    Assert::AreEqual(L"HasLibraryQueue", raisedProperties[4].c_str());
    Assert::AreEqual(L"IsLibraryQueueEmpty", raisedProperties[5].c_str());
    Assert::AreEqual(L"HistoryJobs", raisedProperties[6].c_str());
    Assert::AreEqual(L"HasHistoryJobs", raisedProperties[7].c_str());
    Assert::AreEqual(L"IsHistoryEmpty", raisedProperties[8].c_str());
    Assert::AreEqual(1, libraryRaiseCount);
    Assert::AreEqual(1, playbackRaiseCount);
    Assert::AreEqual(1, generationRaiseCount);
    Assert::IsTrue(scheduledLibraryContinuation);
    Assert::IsTrue(scheduledHistoryContinuation);
}

TEST_METHOD(ExecutePublishSnapshotCommandReconcilesProjectedCollectionsAndAppliesStablePlan)
{
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState operationState;
    ::Stereo2Spatial::ShellSnapshotState snapshotState;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    ::Stereo2Spatial::ShellViewProjectedSnapshot projectedSnapshot;
    projectedSnapshot.libraryRoots.push_back(::Stereo2Spatial::LibraryRootSnapshot{
        .title = L"Music",
    });
    projectedSnapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Atlas",
    });
    projectedSnapshot.libraryQueue.push_back(::Stereo2Spatial::LibraryQueueSnapshot{
        .queueJobId = 1,
        .title = L"Atlas",
    });
    projectedSnapshot.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
        .jobId = 1,
        .title = L"Atlas",
        .pathText = L"C:\\outputs\\atlas",
    });
    projectedSnapshot.modelInventory.push_back(::Stereo2Spatial::ModelInventorySnapshot{
        .title = L"Recommended",
        .pathText = L"C:\\models\\recommended",
    });
    snapshotState.ApplyLoadedSnapshot(std::move(snapshot), std::move(projectedSnapshot));

    size_t reconciledRoots = 0;
    size_t reconciledTracks = 0;
    size_t reconciledQueue = 0;
    size_t reconciledHistory = 0;
    size_t reconciledModels = 0;
    bool restoredSelections = false;
    bool raisedSnapshotProperties = false;

    auto context = BuildPublicationContext(operationState, snapshotState);
    context.reconcileLibraryRootsView =
        [&](std::vector<::Stereo2Spatial::LibraryRootSnapshot> const& libraryRoots)
    {
        reconciledRoots = libraryRoots.size();
        Assert::IsTrue(operationState.applyingSnapshot);
    };
    context.reconcileLibraryTracksView =
        [&](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& libraryTracks)
    {
        reconciledTracks = libraryTracks.size();
    };
    context.reconcileLibraryQueueView =
        [&](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const& libraryQueue)
    {
        reconciledQueue = libraryQueue.size();
    };
    context.reconcileHistoryJobsView =
        [&](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const& historyJobs)
    {
        reconciledHistory = historyJobs.size();
    };
    context.reconcileModelInventoryView =
        [&](std::vector<::Stereo2Spatial::ModelInventorySnapshot> const& modelInventory)
    {
        reconciledModels = modelInventory.size();
    };
    context.restoreSelectionsFromSnapshot =
        [&]()
    {
        restoredSelections = true;
        Assert::IsTrue(operationState.applyingSnapshot);
    };
    context.raiseSnapshotPropertyChanges =
        [&]()
    {
        raisedSnapshotProperties = true;
        Assert::IsTrue(operationState.applyingSnapshot);
    };

    ::Stereo2Spatial::ExecutePublishSnapshotCommand(context, true);

    Assert::AreEqual(static_cast<size_t>(1), reconciledRoots);
    Assert::AreEqual(static_cast<size_t>(1), reconciledTracks);
    Assert::AreEqual(static_cast<size_t>(1), reconciledQueue);
    Assert::AreEqual(static_cast<size_t>(1), reconciledHistory);
    Assert::AreEqual(static_cast<size_t>(1), reconciledModels);
    Assert::IsTrue(restoredSelections);
    Assert::IsTrue(raisedSnapshotProperties);
    Assert::IsFalse(operationState.applyingSnapshot);
}

TEST_METHOD(ExecutePublishSnapshotCommandRestoresApplyingStateWhenReconcileThrows)
{
    ::Stereo2Spatial::ShellSnapshotPublicationOperationState operationState;
    ::Stereo2Spatial::ShellSnapshotState snapshotState;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    ::Stereo2Spatial::ShellViewProjectedSnapshot projectedSnapshot;
    projectedSnapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Atlas",
    });
    snapshotState.ApplyLoadedSnapshot(std::move(snapshot), std::move(projectedSnapshot));

    auto context = BuildPublicationContext(operationState, snapshotState);
    context.reconcileLibraryTracksView =
        [&](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&)
    {
        Assert::IsTrue(operationState.applyingSnapshot);
        throw std::runtime_error("publish failed");
    };

    bool threw = false;
    try
    {
        ::Stereo2Spatial::ExecutePublishSnapshotCommand(context, false);
    }
    catch (std::runtime_error const& error)
    {
        threw = std::string_view(error.what()) == "publish failed";
    }

    Assert::IsTrue(threw);
    Assert::IsFalse(operationState.applyingSnapshot);
}
}
;
}
