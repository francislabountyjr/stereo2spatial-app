#include "pch.h"

#include "Shell/Library/LibraryQueueRuntimeFactory.h"

#include "Shell/Generation/GenerationJobRunner.h"
#include "Shell/Activity/ShellNotificationWorkflow.h"
#include "Backend/Audio/AudioFile.h"

#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace
{
namespace fs = std::filesystem;

void RunOnDispatcherOrInline(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher)
    {
        (void)dispatcher.TryEnqueue([action]()
                                    { action(); });
        return;
    }

    action();
}

Stereo2Spatial::PreparedGenerationExecutor BuildDefaultLivePreparedGenerationExecutor()
{
    return Stereo2Spatial::PreparedGenerationExecutor(
        [](auto const& job, auto const& progressCallback, auto const& cancellationCallback)
        {
            return Stereo2Spatial::ExecutePreparedGenerationJob(
                job,
                progressCallback,
                cancellationCallback);
        });
}

#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION)
fs::path WriteSimulatedGenerationArtifact(
    fs::path const& outputRoot,
    fs::path const& sourcePath,
    std::wstring_view const fileNameStem)
{
    std::error_code error;
    fs::create_directories(outputRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to create the simulated generation output directory.");
    }

    auto extension = sourcePath.extension().native();
    if (extension.empty())
    {
        extension = L".wav";
    }

    auto const artifactPath = outputRoot / (std::wstring(fileNameStem) + extension);
    fs::copy_file(sourcePath, artifactPath, fs::copy_options::overwrite_existing, error);
    if (error)
    {
        throw std::runtime_error("Failed to write the simulated generation artifact.");
    }

    return artifactPath;
}

Stereo2Spatial::GenerationJobExecutionUpdate ExecuteSimulatedPreparedGenerationJob(
    Stereo2Spatial::PreparedGenerationJob const& job,
    std::function<void(std::wstring_view)> const& progressCallback)
{
    if (progressCallback)
    {
        progressCallback(L"Preparing simulated generation.");
    }

    auto const sourcePath = fs::path(job.inputPath);
    auto const outputRoot = fs::path(job.outputRoot);
    auto const sourceProbe = s2s::audio::ProbeAudioFile(sourcePath);

    auto const spatialArtifactPath =
        WriteSimulatedGenerationArtifact(outputRoot, sourcePath, L"spatial_7.1.4");

    fs::path binauralArtifactPath;
    if (job.writeBinauralArtifact)
    {
        binauralArtifactPath =
            WriteSimulatedGenerationArtifact(outputRoot, sourcePath, L"binaural");
    }

    if (progressCallback)
    {
        progressCallback(L"Finalizing simulated generation.");
    }

    Stereo2Spatial::GenerationJobExecutionUpdate update;
    update.statusDetail = L"Completed generation.";
    update.spatialArtifactPath = spatialArtifactPath.native();
    update.binauralArtifactPath = binauralArtifactPath.native();
    update.warningSummary = L"Simulated generation for packaged UI automation.";
    update.inputSampleRate = static_cast<int64_t>(sourceProbe.sampleRate);
    update.inputChannelCount = static_cast<int64_t>(sourceProbe.channelCount);
    update.inputFrameCount = static_cast<int64_t>(sourceProbe.frameCount);
    update.inputDurationSeconds = sourceProbe.durationSeconds;
    update.outputSampleRate = static_cast<int64_t>(sourceProbe.sampleRate);
    update.outputChannelCount = job.writeBinauralArtifact ? 2 : 12;
    update.outputFrameCount = static_cast<int64_t>(sourceProbe.frameCount);
    update.outputDurationSeconds = sourceProbe.durationSeconds;
    return update;
}

Stereo2Spatial::PreparedGenerationExecutor BuildDefaultSimulatedPreparedGenerationExecutor()
{
    return Stereo2Spatial::PreparedGenerationExecutor(
        [](auto const& job, auto const& progressCallback, auto const&)
        {
            return ExecuteSimulatedPreparedGenerationJob(job, progressCallback);
        });
}
#endif
} // namespace

namespace Stereo2Spatial
{
ShellLibraryQueueRuntime BuildShellLibraryQueueRuntime(
    ShellLibraryQueueRuntimeServices const& services)
{
    ShellLibraryQueueRuntime runtime;
    runtime.startedQueueJob =
        [dispatcher = services.dispatcher, setLibraryQueueItemState = services.setLibraryQueueItemState](
            int64_t const queueJobId)
    {
        RunOnDispatcherOrInline(
            dispatcher,
            [setLibraryQueueItemState, queueJobId]()
            {
                if (!setLibraryQueueItemState)
                {
                    return;
                }

                setLibraryQueueItemState(
                    queueJobId,
                    L"Starting generation.",
                    L"Running",
                    false,
                    true,
                    false,
                    false);
            });
    };
    runtime.reportQueueJobProgress =
        [progressState = services.progressState, progressContext = services.progressContext](
            int64_t const queueJobId,
            std::wstring_view const statusDetail)
    {
        QueueCoalescedQueueSummaryUpdate(
            progressState,
            progressContext,
            queueJobId,
            statusDetail);
    };
    runtime.clearQueueJobProgress =
        [progressState = services.progressState](int64_t const queueJobId)
    {
        ClearPendingQueueSummaryUpdate(progressState, queueJobId);
    };
    runtime.makePreparedGenerationExecutor =
        [simulateGenerationForAutomation = services.simulateGenerationForAutomation,
         livePreparedGenerationExecutorFactory = services.livePreparedGenerationExecutorFactory,
         simulatedPreparedGenerationExecutorFactory = services.simulatedPreparedGenerationExecutorFactory]()
    {
        if (simulateGenerationForAutomation)
        {
            if (simulatedPreparedGenerationExecutorFactory)
            {
                return simulatedPreparedGenerationExecutorFactory();
            }
#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION)
            return BuildDefaultSimulatedPreparedGenerationExecutor();
#endif
        }

        if (livePreparedGenerationExecutorFactory)
        {
            return livePreparedGenerationExecutorFactory();
        }

        return BuildDefaultLivePreparedGenerationExecutor();
    };
    runtime.executeQueueFinishedNotification =
        [queueCompletionNotificationsEnabled = services.queueCompletionNotificationsEnabled,
         executeQueueFinishedNotification = services.executeQueueFinishedNotification](
            int const processedCount,
            int const completedCount,
            int const failedCount)
    {
        auto const notificationsEnabled =
            queueCompletionNotificationsEnabled &&
            queueCompletionNotificationsEnabled();
        if (executeQueueFinishedNotification)
        {
            executeQueueFinishedNotification(
                notificationsEnabled,
                processedCount,
                completedCount,
                failedCount);
            return;
        }

        Stereo2Spatial::ExecuteQueueFinishedNotification(
            notificationsEnabled,
            processedCount,
            completedCount,
            failedCount);
    };
    return runtime;
}
} // namespace Stereo2Spatial
