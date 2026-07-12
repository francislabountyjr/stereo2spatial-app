#include "pch.h"
#include "Shell/Library/LibraryQueueCommands.h"

#include "Shell/Library/LibraryQueueCommands.Internal.h"

using namespace winrt;
using namespace Windows::Foundation;

using Stereo2Spatial::Detail::LibraryQueueCommands::ApplyRefreshedTracks;
using Stereo2Spatial::Detail::LibraryQueueCommands::BuildQueueRequest;
using Stereo2Spatial::Detail::LibraryQueueCommands::ExecuteEnqueueLibraryGenerationPlan;
using Stereo2Spatial::Detail::LibraryQueueCommands::ToMessageHString;

namespace Stereo2Spatial
{
IAsyncAction ExecuteQueueLibraryTrackGenerationCommandAsync(
    ShellLibraryQueueCommandContext context,
    int64_t const trackId)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (trackId == 0)
        {
            context.updateActionSummary(L"The selected library track is invalid.");
            co_return;
        }

        auto const selectedModel = context.selectedModelDetails ? context.selectedModelDetails() : std::optional<ShellSelectedModelDetails>{};
        if (!selectedModel || !::Stereo2Spatial::IsValidatedModelBundleStatus(selectedModel->status))
        {
            context.updateActionSummary(L"Select a validated model bundle before queueing library generation.");
            co_return;
        }

        ShellLibraryGenerationQueueRequest request;
        try
        {
            request = BuildQueueRequest(context, *selectedModel);
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"queue.inspect_model_single",
                L"Inspecting the selected model before queueing a library track failed.",
                error);
            context.updateActionSummary(
                hstring{L"The selected model bundle is no longer valid: "} +
                ToMessageHString(error));
            co_return;
        }

        auto const plan = BuildSingleLibraryTrackQueuePlan(
            context.projectedLibraryTracks ? context.projectedLibraryTracks() : std::vector<LibraryTrackSnapshot>{},
            trackId,
            context.autoDeleteSpatialArtifactEnabled && context.autoDeleteSpatialArtifactEnabled(),
            context.autoSkipBinauralArtifactEnabled && context.autoSkipBinauralArtifactEnabled(),
            request.outputMode);
        if (!plan.failureSummary.empty())
        {
            context.updateActionSummary(hstring{plan.failureSummary});
            co_return;
        }

        hstring errorSummary;
        ShellLibraryGenerationQueueExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            result = ExecuteEnqueueLibraryGenerationPlan(
                context,
                request,
                plan);
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"queue.enqueue_single",
                L"Queueing a single library track failed.",
                error);
            errorSummary = hstring{L"Failed to queue library generation: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"queue.enqueue_single",
                L"Queueing a single library track failed.");
            errorSummary = L"Failed to queue library generation.";
        }

        co_await ui;
        onUiThread = true;

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        ApplyRefreshedTracks(context, result.refreshedTracks);
        if (context.applyProjectedLibraryTrackUpdate)
        {
            for (auto const& refreshedTrack : result.refreshedTracks)
            {
                context.applyProjectedLibraryTrackUpdate(refreshedTrack);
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
        LogDiagnosticsInfo(
            L"queue.enqueued_single",
            L"Queued a single library track for generation.",
            L"track_id=" + std::to_wstring(plan.workItems.front().trackId) +
                L"; title=" + plan.workItems.front().title +
                L"; model=" + selectedModel->title);
        context.updateActionSummary(hstring{BuildLibraryGenerationQueueSummary(plan, false)});
        if (context.pumpLibraryGenerationQueue)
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
                L"queue.enqueue_single_async",
                L"Queueing a single library track failed unexpectedly.",
                L"Couldn't queue library generation.");
        }
    }
}

IAsyncAction ExecuteQueueSelectedLibraryTrackGenerationCommandAsync(
    ShellLibraryQueueCommandContext context,
    bool const allowRegenerationWhenReady)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        auto const selectedModel = context.selectedModelDetails ? context.selectedModelDetails() : std::optional<ShellSelectedModelDetails>{};
        if (!selectedModel || !::Stereo2Spatial::IsValidatedModelBundleStatus(selectedModel->status))
        {
            context.updateActionSummary(L"Select a validated model bundle before queueing library generation.");
            co_return;
        }

        ShellLibraryGenerationQueueRequest request;
        try
        {
            request = BuildQueueRequest(context, *selectedModel);
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"queue.inspect_model_bulk",
                L"Inspecting the selected model before queueing selected library tracks failed.",
                error);
            context.updateActionSummary(
                hstring{L"The selected model bundle is no longer valid: "} +
                ToMessageHString(error));
            co_return;
        }

        auto const plan = BuildBulkLibraryTrackQueuePlan(
            context.projectedLibraryTracks ? context.projectedLibraryTracks() : std::vector<LibraryTrackSnapshot>{},
            context.selectedLibraryTrackIds ? context.selectedLibraryTrackIds() : std::vector<int64_t>{},
            context.autoDeleteSpatialArtifactEnabled && context.autoDeleteSpatialArtifactEnabled(),
            context.autoSkipBinauralArtifactEnabled && context.autoSkipBinauralArtifactEnabled(),
            allowRegenerationWhenReady,
            request.outputMode);
        if (!plan.failureSummary.empty())
        {
            context.updateActionSummary(hstring{plan.failureSummary});
            co_return;
        }

        hstring errorSummary;
        ShellLibraryGenerationQueueExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        try
        {
            result = ExecuteEnqueueLibraryGenerationPlan(
                context,
                request,
                plan);
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"queue.enqueue_bulk",
                L"Queueing selected library tracks failed.",
                error);
            errorSummary = hstring{L"Failed to queue the selected tracks: "} + ToMessageHString(error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"queue.enqueue_bulk",
                L"Queueing selected library tracks failed.");
            errorSummary = L"Failed to queue the selected tracks.";
        }

        co_await ui;
        onUiThread = true;

        if (!errorSummary.empty())
        {
            context.updateActionSummary(errorSummary);
            co_return;
        }

        ApplyRefreshedTracks(context, result.refreshedTracks);
        if (context.replaceLatestLibraryQueue)
        {
            context.replaceLatestLibraryQueue(std::move(result.refreshedQueue));
        }
        if (context.applyProjectedLibraryTrackUpdates)
        {
            context.applyProjectedLibraryTrackUpdates(result.refreshedTracks);
        }
        if (context.refreshProjectedLibraryQueueView)
        {
            context.refreshProjectedLibraryQueueView();
        }
        LogDiagnosticsInfo(
            L"queue.enqueued_bulk",
            L"Queued multiple library tracks for generation.",
            L"queued=" + std::to_wstring(plan.workItems.size()) +
                L"; skipped=" + std::to_wstring(plan.skippedCount) +
                L"; model=" + selectedModel->title);
        context.updateActionSummary(hstring{BuildLibraryGenerationQueueSummary(plan, true)});
        if (context.pumpLibraryGenerationQueue)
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
                L"queue.enqueue_bulk_async",
                L"Queueing selected library tracks failed unexpectedly.",
                L"Couldn't queue the selected tracks.");
        }
    }
}
} // namespace Stereo2Spatial
