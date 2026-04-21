#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Catalog/CatalogCollectionPresenter.h"

#include <CppUnitTest.h>

#include <exception>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;

namespace
{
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

::Stereo2Spatial::ShellCatalogProjectionCommandContext BuildDefaultContext(
    ::Stereo2Spatial::ShellSnapshotState& state)
{
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext context{
        .stateRootPath = L"C:\\state",
        .snapshotState = state,
    };
    context.currentProjectionOptions =
        []()
    {
        return ::Stereo2Spatial::ShellViewProjectionOptions{};
    };
    context.reconcileLibraryTracksView =
        [](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&) {};
    context.reconcileLibraryQueueView =
        [](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const&) {};
    context.reconcileHistoryJobsView =
        [](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const&) {};
    context.applyPublicationPlan =
        [](::Stereo2Spatial::ShellSnapshotPublicationPlan const&) {};
    context.tryApplyVisibleLibraryTrackSnapshot =
        [](int64_t, ::Stereo2Spatial::LibraryTrackSnapshot const&)
    {
        return ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::NotVisible;
    };
    context.updateActionSummary =
        [](hstring const&) {};
    context.reportUnexpectedAsyncFailure =
        [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {};
    context.loadLibraryTrackPage =
        [](std::wstring_view, ::Stereo2Spatial::ShellViewProjectionOptions const&, uint32_t, uint32_t)
    {
        return ::Stereo2Spatial::ShellLibraryTrackPageResult{};
    };
    context.loadHistoryJobPage =
        [](std::wstring_view, std::wstring_view, uint32_t, uint32_t)
    {
        return ::Stereo2Spatial::ShellHistoryJobPageResult{};
    };
    return context;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellCatalogProjectionCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(RefreshProjectedLibraryTracksViewRebuildsProjectionAndAppliesPlan)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(RefreshProjectedLibraryQueueViewFiltersSearchWithoutRebindingQueueCollection)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(RefreshProjectedLibraryQueueViewRaisesStateChangesWhenQueueEmptinessChanges)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ReconcileLibraryQueueCollectionRemovesCompletedItemWithoutReinsertingRemainingCards)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ApplyProjectedLibraryTrackUpdateUsesVisibleFastPath)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ApplyProjectedLibraryTrackUpdateSkipsRefreshWhenTrackIsNotVisible)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ApplyProjectedLibraryTrackUpdateRefreshesWhenVisibleFastPathRequiresRefresh)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(EnsureLibraryTracksLoadedCommandAppendsAndRefreshesProjection)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()
                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(EnsureLibraryTracksLoadedCommandDropsStaleResults)
                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(EnsureLibraryTracksLoadedCommandSearchLoadsPagesUntilProjectedResultsExist)
                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(EnsureHistoryJobsLoadedCommandAppendsAndRefreshesProjection)
                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(EnsureHistoryJobsLoadedCommandSearchLoadsPagesUntilProjectedResultsExist)
                                                                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                        TEST_METHOD(RefreshProjectedLibraryTracksViewRebuildsProjectionAndAppliesPlan){
                                                                                                                                                            ::Stereo2Spatial::ShellSnapshotState state;
::Stereo2Spatial::ShellDataSnapshot snapshot;
snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
    .trackId = 1,
    .title = L"Atlas",
    .summary = L"Spatial mix",
});
snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
    .trackId = 2,
    .title = L"Beacon",
    .summary = L"Stereo mix",
});
::Stereo2Spatial::ShellViewProjectedSnapshot projected;
projected.libraryTracks = snapshot.libraryTracks;
state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

std::vector<std::wstring> reconciledTitles;
::Stereo2Spatial::ShellSnapshotPublicationPlan appliedPlan;

auto context = BuildDefaultContext(state);
context.currentProjectionOptions =
    []()
{
    ::Stereo2Spatial::ShellViewProjectionOptions options;
    options.searchQuery = L"atlas";
    return options;
};
context.reconcileLibraryTracksView =
    [&reconciledTitles](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& libraryTracks)
{
    reconciledTitles.clear();
    for (auto const& track : libraryTracks)
    {
        reconciledTitles.push_back(track.title);
    }
};
context.applyPublicationPlan =
    [&appliedPlan](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
{
    appliedPlan = plan;
};

::Stereo2Spatial::ExecuteRefreshProjectedLibraryTracksView(context);

Assert::AreEqual(1, static_cast<int>(state.ProjectedSnapshot().libraryTracks.size()));
Assert::AreEqual(L"Atlas", state.ProjectedSnapshot().libraryTracks.front().title.c_str());
Assert::AreEqual(1, static_cast<int>(reconciledTitles.size()));
Assert::AreEqual(L"Atlas", reconciledTitles.front().c_str());
Assert::IsTrue(appliedPlan.restoreSelections);
Assert::IsTrue(appliedPlan.raiseLibraryTrackCollectionProperty);
Assert::IsTrue(appliedPlan.raiseLibraryPropertyChanges);
Assert::IsTrue(appliedPlan.scheduleLibraryTrackContinuation);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(RefreshProjectedLibraryQueueViewFiltersSearchWithoutRebindingQueueCollection)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryQueue.push_back(::Stereo2Spatial::LibraryQueueSnapshot{
        .queueJobId = 1,
        .title = L"Atlas",
        .summary = L"Queued",
        .status = L"Queued",
    });
    snapshot.libraryQueue.push_back(::Stereo2Spatial::LibraryQueueSnapshot{
        .queueJobId = 2,
        .title = L"Beacon",
        .summary = L"Generating",
        .status = L"Running",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryQueue = snapshot.libraryQueue;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    std::vector<int64_t> reconciledQueueIds;
    ::Stereo2Spatial::ShellSnapshotPublicationPlan appliedPlan;

    auto context = BuildDefaultContext(state);
    context.currentProjectionOptions =
        []()
    {
        ::Stereo2Spatial::ShellViewProjectionOptions options;
        options.searchQuery = L"running";
        return options;
    };
    context.reconcileLibraryQueueView =
        [&reconciledQueueIds](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const& libraryQueue)
    {
        reconciledQueueIds.clear();
        for (auto const& queueItem : libraryQueue)
        {
            reconciledQueueIds.push_back(queueItem.queueJobId);
        }
    };
    context.applyPublicationPlan =
        [&appliedPlan](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
    {
        appliedPlan = plan;
    };

    ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(context);

    Assert::AreEqual(1, static_cast<int>(state.ProjectedSnapshot().libraryQueue.size()));
    Assert::AreEqual(static_cast<int64_t>(2), state.ProjectedSnapshot().libraryQueue.front().queueJobId);
    Assert::AreEqual(1, static_cast<int>(reconciledQueueIds.size()));
    Assert::AreEqual(static_cast<int64_t>(2), reconciledQueueIds.front());
    Assert::IsFalse(appliedPlan.raiseLibraryQueueCollectionProperty);
    Assert::IsFalse(appliedPlan.raiseLibraryQueueStateProperties);
    Assert::IsFalse(appliedPlan.restoreSelections);
}

TEST_METHOD(RefreshProjectedLibraryQueueViewRaisesStateChangesWhenQueueEmptinessChanges)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryQueue.push_back(::Stereo2Spatial::LibraryQueueSnapshot{
        .queueJobId = 1,
        .title = L"Atlas",
        .summary = L"Queued",
        .status = L"Queued",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryQueue = snapshot.libraryQueue;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellSnapshotPublicationPlan appliedPlan;

    auto context = BuildDefaultContext(state);
    context.reconcileLibraryQueueView =
        [](std::vector<::Stereo2Spatial::LibraryQueueSnapshot> const&) {};
    context.applyPublicationPlan =
        [&appliedPlan](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
    {
        appliedPlan = plan;
    };

    state.ReplaceLibraryQueue({});
    ::Stereo2Spatial::ExecuteRefreshProjectedLibraryQueueView(context);

    Assert::IsTrue(appliedPlan.raiseLibraryQueueStateProperties);
    Assert::IsFalse(appliedPlan.raiseLibraryQueueCollectionProperty);
    Assert::IsTrue(state.ProjectedSnapshot().libraryQueue.empty());
}

TEST_METHOD(ReconcileLibraryQueueCollectionRemovesCompletedItemWithoutReinsertingRemainingCards)
{
    RunAsyncAction(
        [&]() -> winrt::Windows::Foundation::IAsyncAction
        {
            ::Stereo2Spatial::ShellCatalogCollectionPresenterState presenterState;
            auto const queueVector =
                winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::LibraryQueueItem>();
            ::Stereo2Spatial::ShellCatalogCollectionPresenterContext presenterContext{
                .state = presenterState,
                .libraryQueue = queueVector,
            };

            ::Stereo2Spatial::ReconcileLibraryQueueCollection(
                presenterContext,
                {
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 1,
                        .title = L"First",
                        .summary = L"Running",
                        .status = L"Running",
                    },
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 2,
                        .title = L"Second",
                        .summary = L"Queued",
                        .status = L"Queued",
                    },
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 3,
                        .title = L"Third",
                        .summary = L"Queued",
                        .status = L"Queued",
                    },
                });

            std::vector<winrt::Windows::Foundation::Collections::CollectionChange> changes;
            std::vector<uint32_t> indices;
            auto const token = queueVector.VectorChanged(
                [&changes, &indices](auto&&, auto const& args)
                {
                    changes.push_back(args.CollectionChange());
                    indices.push_back(args.Index());
                });

            ::Stereo2Spatial::ReconcileLibraryQueueCollection(
                presenterContext,
                {
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 2,
                        .title = L"Second",
                        .summary = L"Running next",
                        .status = L"Running",
                    },
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 3,
                        .title = L"Third",
                        .summary = L"Queued",
                        .status = L"Queued",
                    },
                });

            queueVector.VectorChanged(token);

            Assert::AreEqual(2, static_cast<int>(queueVector.Size()));
            Assert::AreEqual(static_cast<int64_t>(2), queueVector.GetAt(0).QueueJobId());
            Assert::AreEqual(static_cast<int64_t>(3), queueVector.GetAt(1).QueueJobId());
            Assert::AreEqual(1, static_cast<int>(changes.size()));
            Assert::AreEqual(
                static_cast<int>(winrt::Windows::Foundation::Collections::CollectionChange::ItemRemoved),
                static_cast<int>(changes.front()));
            Assert::AreEqual(0u, indices.front());
            co_return;
        });
}

TEST_METHOD(ApplyProjectedLibraryTrackUpdateUsesVisibleFastPath)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 7,
        .title = L"Atlas",
        .status = L"Queued",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    int reconcileCount = 0;
    bool fastPathApplied = false;
    std::wstring appliedStatus;

    auto context = BuildDefaultContext(state);
    context.reconcileLibraryTracksView =
        [&reconcileCount](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&)
    {
        ++reconcileCount;
    };
    context.tryApplyVisibleLibraryTrackSnapshot =
        [&fastPathApplied, &appliedStatus](int64_t const trackId, ::Stereo2Spatial::LibraryTrackSnapshot const& projectedTrack)
    {
        fastPathApplied = trackId == 7;
        appliedStatus = projectedTrack.status;
        return ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::UpdatedInPlace;
    };

    ::Stereo2Spatial::ExecuteApplyProjectedLibraryTrackUpdate(
        context,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas",
            .status = L"Completed",
        });

    Assert::IsTrue(fastPathApplied);
    Assert::AreEqual(L"Completed", appliedStatus.c_str());
    Assert::AreEqual(0, reconcileCount);
    Assert::AreEqual(
        L"Completed",
        state.ProjectedSnapshot().libraryTracks.front().status.c_str());
}

TEST_METHOD(ApplyProjectedLibraryTrackUpdateSkipsRefreshWhenTrackIsNotVisible)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 7,
        .title = L"Atlas",
        .status = L"Queued",
    });
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 8,
        .title = L"Beacon",
        .status = L"Queued",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    int reconcileCount = 0;
    bool fastPathAttempted = false;

    auto context = BuildDefaultContext(state);
    context.reconcileLibraryTracksView =
        [&reconcileCount](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&)
    {
        ++reconcileCount;
    };
    context.tryApplyVisibleLibraryTrackSnapshot =
        [&fastPathAttempted](int64_t const trackId, ::Stereo2Spatial::LibraryTrackSnapshot const&)
    {
        fastPathAttempted = trackId == 8;
        return ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::NotVisible;
    };

    ::Stereo2Spatial::ExecuteApplyProjectedLibraryTrackUpdate(
        context,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 8,
            .title = L"Beacon",
            .status = L"Completed",
        });

    Assert::IsTrue(fastPathAttempted);
    Assert::AreEqual(0, reconcileCount);
    Assert::AreEqual(
        L"Completed",
        state.ProjectedSnapshot().libraryTracks.back().status.c_str());
}

TEST_METHOD(ApplyProjectedLibraryTrackUpdateRefreshesWhenVisibleFastPathRequiresRefresh)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 7,
        .title = L"Atlas",
        .browseSummary = L"Artist | Album",
        .status = L"Queued",
        .pathText = LR"(C:\music\atlas.wav)",
        .artist = L"Artist",
        .albumTitle = L"Album",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    int reconcileCount = 0;
    bool fastPathAttempted = false;
    std::wstring reconciledTitle;

    auto context = BuildDefaultContext(state);
    context.reconcileLibraryTracksView =
        [&reconcileCount, &reconciledTitle](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& libraryTracks)
    {
        ++reconcileCount;
        reconciledTitle = libraryTracks.empty()
                              ? std::wstring{}
                              : libraryTracks.front().title;
    };
    context.tryApplyVisibleLibraryTrackSnapshot =
        [&fastPathAttempted](int64_t const trackId, ::Stereo2Spatial::LibraryTrackSnapshot const&)
    {
        fastPathAttempted = trackId == 7;
        return ::Stereo2Spatial::ShellVisibleLibraryTrackUpdateResult::RequiresRefresh;
    };

    ::Stereo2Spatial::ExecuteApplyProjectedLibraryTrackUpdate(
        context,
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas (Retagged)",
            .browseSummary = L"Updated Artist | Updated Album",
            .status = L"Completed",
            .pathText = LR"(C:\music\atlas.wav)",
            .artist = L"Updated Artist",
            .albumTitle = L"Updated Album",
        });

    Assert::IsTrue(fastPathAttempted);
    Assert::AreEqual(1, reconcileCount);
    Assert::AreEqual(L"Atlas (Retagged)", reconciledTitle.c_str());
    Assert::AreEqual(
        L"Atlas (Retagged)",
        state.ProjectedSnapshot().libraryTracks.front().title.c_str());
}

TEST_METHOD(EnsureLibraryTracksLoadedCommandAppendsAndRefreshesProjection)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTrackTotalCount = 3;
    snapshot.libraryTracksFullyLoaded = false;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Atlas",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellCatalogProjectionOperationState operationState;
    int reconcileCount = 0;
    size_t projectedTrackCount = 0;
    ::Stereo2Spatial::ShellSnapshotPublicationPlan appliedPlan;

    auto context = BuildDefaultContext(state);
    context.reconcileLibraryTracksView =
        [&reconcileCount, &projectedTrackCount](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& libraryTracks)
    {
        ++reconcileCount;
        projectedTrackCount = libraryTracks.size();
    };
    context.applyPublicationPlan =
        [&appliedPlan](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
    {
        appliedPlan = plan;
    };
    context.loadLibraryTrackPage =
        [](
            std::wstring_view const stateRootPath,
            ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
            uint32_t const offset,
            uint32_t const limit)
    {
        Assert::AreEqual(L"C:\\state", std::wstring(stateRootPath).c_str());
        Assert::AreEqual(L"", projectionOptions.searchQuery.c_str());
        Assert::AreEqual(static_cast<uint32_t>(1), offset);
        Assert::AreEqual(static_cast<uint32_t>(2), limit);
        ::Stereo2Spatial::ShellLibraryTrackPageResult result;
        result.totalCount = 3;
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .title = L"Beacon",
        });
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 3,
            .title = L"Comet",
        });
        return result;
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteEnsureLibraryTracksLoadedCommandAsync(
                context,
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(operationState),
                3,
                80);
        });

    Assert::IsFalse(operationState.libraryTrackPageLoadInFlight);
    Assert::AreEqual(3, static_cast<int>(state.LatestSnapshot().libraryTracks.size()));
    Assert::AreEqual(3, static_cast<int>(state.ProjectedSnapshot().libraryTracks.size()));
    Assert::AreEqual(static_cast<size_t>(3), projectedTrackCount);
    Assert::AreEqual(1, reconcileCount);
    Assert::IsTrue(appliedPlan.raiseLibraryTrackCollectionProperty);
    Assert::IsTrue(appliedPlan.scheduleLibraryTrackContinuation);
}

TEST_METHOD(EnsureLibraryTracksLoadedCommandDropsStaleResults)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTrackTotalCount = 4;
    snapshot.libraryTracksFullyLoaded = false;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Atlas",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.libraryTracks = snapshot.libraryTracks;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellCatalogProjectionOperationState operationState;
    std::wstring searchQuery = L"atlas";
    int reconcileCount = 0;

    auto context = BuildDefaultContext(state);
    context.currentProjectionOptions =
        [&searchQuery]()
    {
        ::Stereo2Spatial::ShellViewProjectionOptions options;
        options.searchQuery = searchQuery;
        return options;
    };
    context.reconcileLibraryTracksView =
        [&reconcileCount](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&)
    {
        ++reconcileCount;
    };
    context.loadLibraryTrackPage =
        [&searchQuery](
            std::wstring_view,
            ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
            uint32_t,
            uint32_t)
    {
        Assert::AreEqual(searchQuery.c_str(), projectionOptions.searchQuery.c_str());
        searchQuery = L"beacon";
        ::Stereo2Spatial::ShellLibraryTrackPageResult result;
        result.totalCount = 4;
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .title = L"Beacon",
        });
        return result;
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteEnsureLibraryTracksLoadedCommandAsync(
                context,
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(operationState),
                3,
                80);
        });

    Assert::IsFalse(operationState.libraryTrackPageLoadInFlight);
    Assert::AreEqual(1, static_cast<int>(state.LatestSnapshot().libraryTracks.size()));
    Assert::AreEqual(0, reconcileCount);
}

TEST_METHOD(EnsureLibraryTracksLoadedCommandSearchLoadsPagesUntilProjectedResultsExist)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.libraryTrackTotalCount = 5;
    snapshot.libraryTracksFullyLoaded = false;
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 1,
        .title = L"Atlas",
    });
    snapshot.libraryTracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
        .trackId = 2,
        .title = L"Beacon",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellCatalogProjectionOperationState operationState;
    int loadCallCount = 0;
    int reconcileCount = 0;

    auto context = BuildDefaultContext(state);
    context.currentProjectionOptions =
        []()
    {
        ::Stereo2Spatial::ShellViewProjectionOptions options;
        options.searchQuery = L"needle";
        return options;
    };
    context.reconcileLibraryTracksView =
        [&reconcileCount](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&)
    {
        ++reconcileCount;
    };
    context.loadLibraryTrackPage =
        [&loadCallCount](
            std::wstring_view const stateRootPath,
            ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
            uint32_t const offset,
            uint32_t const limit)
    {
        ++loadCallCount;
        Assert::AreEqual(L"C:\\state", std::wstring(stateRootPath).c_str());
        Assert::AreEqual(L"needle", projectionOptions.searchQuery.c_str());
        Assert::AreEqual(static_cast<uint32_t>(2), offset);
        Assert::AreEqual(static_cast<uint32_t>(3), limit);
        ::Stereo2Spatial::ShellLibraryTrackPageResult result;
        result.totalCount = 5;
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 3,
            .title = L"Comet",
        });
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 4,
            .title = L"Needle Track",
        });
        result.tracks.push_back(::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 5,
            .title = L"Delta",
        });
        return result;
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteEnsureLibraryTracksLoadedCommandAsync(
                context,
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(operationState),
                1,
                80);
        });

    Assert::IsFalse(operationState.libraryTrackPageLoadInFlight);
    Assert::AreEqual(1, loadCallCount);
    Assert::IsTrue(state.LatestSnapshot().libraryTracksFullyLoaded);
    Assert::AreEqual(5, static_cast<int>(state.LatestSnapshot().libraryTracks.size()));
    Assert::AreEqual(1, static_cast<int>(state.ProjectedSnapshot().libraryTracks.size()));
    Assert::AreEqual(L"Needle Track", state.ProjectedSnapshot().libraryTracks.front().title.c_str());
    Assert::AreEqual(1, reconcileCount);
}

TEST_METHOD(EnsureHistoryJobsLoadedCommandAppendsAndRefreshesProjection)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.historyJobTotalCount = 3;
    snapshot.historyJobsFullyLoaded = false;
    snapshot.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
        .jobId = 1,
        .title = L"Atlas",
        .pathText = L"C:\\outputs\\atlas",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    projected.historyJobs = snapshot.historyJobs;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellCatalogProjectionOperationState operationState;
    int reconcileCount = 0;
    size_t projectedHistoryCount = 0;
    ::Stereo2Spatial::ShellSnapshotPublicationPlan appliedPlan;

    auto context = BuildDefaultContext(state);
    context.reconcileHistoryJobsView =
        [&reconcileCount, &projectedHistoryCount](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const& historyJobs)
    {
        ++reconcileCount;
        projectedHistoryCount = historyJobs.size();
    };
    context.applyPublicationPlan =
        [&appliedPlan](::Stereo2Spatial::ShellSnapshotPublicationPlan const& plan)
    {
        appliedPlan = plan;
    };
    context.loadHistoryJobPage =
        [](
            std::wstring_view const stateRootPath,
            std::wstring_view const searchQuery,
            uint32_t const offset,
            uint32_t const limit)
    {
        Assert::AreEqual(L"C:\\state", std::wstring(stateRootPath).c_str());
        Assert::AreEqual(L"", std::wstring(searchQuery).c_str());
        Assert::AreEqual(static_cast<uint32_t>(1), offset);
        Assert::AreEqual(static_cast<uint32_t>(2), limit);
        ::Stereo2Spatial::ShellHistoryJobPageResult result;
        result.totalCount = 3;
        result.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
            .jobId = 2,
            .title = L"Beacon",
            .pathText = L"C:\\outputs\\beacon",
        });
        result.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
            .jobId = 3,
            .title = L"Comet",
            .pathText = L"C:\\outputs\\comet",
        });
        return result;
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteEnsureHistoryJobsLoadedCommandAsync(
                context,
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(operationState),
                3,
                120);
        });

    Assert::IsFalse(operationState.historyJobPageLoadInFlight);
    Assert::AreEqual(3, static_cast<int>(state.LatestSnapshot().historyJobs.size()));
    Assert::AreEqual(3, static_cast<int>(state.ProjectedSnapshot().historyJobs.size()));
    Assert::AreEqual(static_cast<size_t>(3), projectedHistoryCount);
    Assert::AreEqual(1, reconcileCount);
    Assert::IsTrue(appliedPlan.raiseHistoryCollectionProperty);
    Assert::IsTrue(appliedPlan.raiseHistoryStateProperties);
    Assert::IsTrue(appliedPlan.scheduleHistoryContinuation);
}

TEST_METHOD(EnsureHistoryJobsLoadedCommandSearchLoadsPagesUntilProjectedResultsExist)
{
    ::Stereo2Spatial::ShellSnapshotState state;
    ::Stereo2Spatial::ShellDataSnapshot snapshot;
    snapshot.historyJobTotalCount = 5;
    snapshot.historyJobsFullyLoaded = false;
    snapshot.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
        .jobId = 1,
        .title = L"Atlas",
        .pathText = L"C:\\outputs\\atlas",
    });
    snapshot.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
        .jobId = 2,
        .title = L"Beacon",
        .pathText = L"C:\\outputs\\beacon",
    });
    ::Stereo2Spatial::ShellViewProjectedSnapshot projected;
    state.ApplyLoadedSnapshot(std::move(snapshot), std::move(projected));

    ::Stereo2Spatial::ShellCatalogProjectionOperationState operationState;
    int loadCallCount = 0;
    int reconcileCount = 0;

    auto context = BuildDefaultContext(state);
    context.currentProjectionOptions =
        []()
    {
        ::Stereo2Spatial::ShellViewProjectionOptions options;
        options.searchQuery = L"needle";
        return options;
    };
    context.reconcileHistoryJobsView =
        [&reconcileCount](std::vector<::Stereo2Spatial::HistoryJobSnapshot> const&)
    {
        ++reconcileCount;
    };
    context.loadHistoryJobPage =
        [&loadCallCount](
            std::wstring_view const stateRootPath,
            std::wstring_view const searchQuery,
            uint32_t const offset,
            uint32_t const limit)
    {
        ++loadCallCount;
        Assert::AreEqual(L"C:\\state", std::wstring(stateRootPath).c_str());
        Assert::AreEqual(L"needle", std::wstring(searchQuery).c_str());
        Assert::AreEqual(static_cast<uint32_t>(2), offset);
        Assert::AreEqual(static_cast<uint32_t>(3), limit);
        ::Stereo2Spatial::ShellHistoryJobPageResult result;
        result.totalCount = 5;
        result.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
            .jobId = 3,
            .title = L"Comet",
            .pathText = L"C:\\outputs\\comet",
        });
        result.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
            .jobId = 4,
            .title = L"needle-history",
            .pathText = L"C:\\outputs\\needle",
        });
        result.historyJobs.push_back(::Stereo2Spatial::HistoryJobSnapshot{
            .jobId = 5,
            .title = L"Delta",
            .pathText = L"C:\\outputs\\delta",
        });
        return result;
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteEnsureHistoryJobsLoadedCommandAsync(
                context,
                ::Stereo2Spatial::BindShellCatalogProjectionOperationState(operationState),
                1,
                120);
        });

    Assert::IsFalse(operationState.historyJobPageLoadInFlight);
    Assert::AreEqual(1, loadCallCount);
    Assert::IsTrue(state.LatestSnapshot().historyJobsFullyLoaded);
    Assert::AreEqual(5, static_cast<int>(state.LatestSnapshot().historyJobs.size()));
    Assert::AreEqual(1, static_cast<int>(state.ProjectedSnapshot().historyJobs.size()));
    Assert::AreEqual(L"needle-history", state.ProjectedSnapshot().historyJobs.front().title.c_str());
    Assert::AreEqual(1, reconcileCount);
}
}
;
}
