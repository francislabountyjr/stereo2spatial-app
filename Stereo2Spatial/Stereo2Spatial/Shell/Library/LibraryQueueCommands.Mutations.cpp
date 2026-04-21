#include "pch.h"
#include "Shell/Library/LibraryQueueCommands.h"

#include "Shell/Library/LibraryQueueCommands.Internal.h"

using namespace winrt;
using namespace Windows::Foundation;

using Stereo2Spatial::Detail::LibraryQueueCommands::ApplyRefreshedTracks;
using Stereo2Spatial::Detail::LibraryQueueCommands::ExecuteDeleteLibraryArtifacts;
using Stereo2Spatial::Detail::LibraryQueueCommands::ExecuteModifyLibraryQueueJob;
using Stereo2Spatial::Detail::LibraryQueueCommands::ToMessageHString;

namespace Stereo2Spatial
{
IAsyncAction ExecuteDeleteSelectedLibraryArtifactsCommandAsync(
    ShellLibraryQueueCommandContext context,
    bool const deleteSpatialArtifacts,
    bool const deleteBinauralArtifacts)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (!deleteSpatialArtifacts && !deleteBinauralArtifacts)
        {
            co_return;
        }

        auto const plan = BuildDeleteLibraryArtifactsPlan(
            context.projectedLibraryTracks ? context.projectedLibraryTracks() : std::vector<LibraryTrackSnapshot>{},
            context.selectedLibraryTrackIds ? context.selectedLibraryTrackIds() : std::vector<int64_t>{},
            deleteSpatialArtifacts,
            deleteBinauralArtifacts);
        if (!plan.failureSummary.empty())
        {
            context.updateActionSummary(hstring{plan.failureSummary});
            co_return;
        }

        hstring errorSummary;
        ShellLibraryArtifactDeletionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            result = ExecuteDeleteLibraryArtifacts(
                context,
                plan,
                deleteSpatialArtifacts,
                deleteBinauralArtifacts);
        }
        catch (std::exception const& error)
        {
            errorSummary = hstring{L"Failed to delete generated files: "} + ToMessageHString(error);
        }
        catch (...)
        {
            errorSummary = L"Failed to delete generated files.";
        }

        co_await ui;
        onUiThread = true;

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        ApplyRefreshedTracks(context, result.refreshedTracks);
        if (context.applyProjectedLibraryTrackUpdates)
        {
            context.applyProjectedLibraryTrackUpdates(result.refreshedTracks);
        }
        context.updateActionSummary(hstring{
            BuildDeleteLibraryArtifactsSummary(
                plan,
                result.deletedCount,
                deleteSpatialArtifacts,
                deleteBinauralArtifacts)});
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"queue.delete_artifacts_async",
                L"Deleting generated artifacts failed unexpectedly.",
                L"Couldn't delete the selected generated files.");
        }
    }
}

IAsyncAction ExecuteModifyLibraryQueueJobCommandAsync(
    ShellLibraryQueueCommandContext context,
    int64_t const queueJobId,
    ShellLibraryQueueMutationAction const action)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (queueJobId == 0)
        {
            context.updateActionSummary(L"The selected queue item is invalid.");
            co_return;
        }

        hstring errorSummary;
        ShellLibraryQueueMutationResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            result = ExecuteModifyLibraryQueueJob(
                context,
                queueJobId,
                action);
        }
        catch (std::exception const& error)
        {
            errorSummary = hstring{L"Failed to change queue state: "} + ToMessageHString(error);
        }
        catch (...)
        {
            errorSummary = L"Failed to change queue state.";
        }

        co_await ui;
        onUiThread = true;

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        if (result.refreshedTrack.has_value())
        {
            if (context.upsertLatestLibraryTrackSnapshot)
            {
                context.upsertLatestLibraryTrackSnapshot(*result.refreshedTrack);
            }
            if (context.applyProjectedLibraryTrackUpdate)
            {
                context.applyProjectedLibraryTrackUpdate(*result.refreshedTrack);
            }
        }
        if (context.replaceLatestLibraryQueue)
        {
            context.replaceLatestLibraryQueue(std::move(result.refreshedQueue));
        }
        if (context.refreshProjectedLibraryQueueView)
        {
            context.refreshProjectedLibraryQueueView();
        }
        context.updateActionSummary(hstring{result.successSummary});

        if (result.shouldPumpQueue && context.pumpLibraryGenerationQueue)
        {
            context.pumpLibraryGenerationQueue();
        }
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        if (context.reportUnexpectedAsyncFailure)
        {
            context.reportUnexpectedAsyncFailure(
                unexpectedError,
                L"queue.modify_async",
                L"Changing queue state failed unexpectedly.",
                L"Couldn't update the selected queue item.");
        }
    }
}
} // namespace Stereo2Spatial
