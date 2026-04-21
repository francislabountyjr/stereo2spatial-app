#include "Shell/Playback/PlaybackWorkflow.h"

namespace
{
using Stereo2Spatial::NativePlaybackCompletionCallback;
using Stereo2Spatial::NativePlaybackProgressCallback;
using Stereo2Spatial::ShellPlaybackCompletionSink;
using Stereo2Spatial::ShellPlaybackDriver;
using Stereo2Spatial::ShellPlaybackProgressSink;
using Stereo2Spatial::ShellPlaybackRuntime;
using Stereo2Spatial::ShellPlaybackUiDispatcher;

bool IsServiceActive(
    std::function<bool()> const& playingProbe,
    std::function<bool()> const& pausedProbe)
{
    return (playingProbe && playingProbe()) ||
           (pausedProbe && pausedProbe());
}

void InvokeAction(std::function<void()> const& action)
{
    if (action)
    {
        action();
    }
}

void InvokeSeek(std::function<void(double)> const& action, double const positionSeconds)
{
    if (action)
    {
        action(positionSeconds);
    }
}

NativePlaybackProgressCallback BuildProgressCallback(
    std::shared_ptr<std::atomic<std::uint64_t>> const& activeGeneration,
    std::uint64_t const playbackGeneration,
    ShellPlaybackUiDispatcher const& dispatcher,
    ShellPlaybackProgressSink const& progressSink)
{
    return [activeGeneration, playbackGeneration, dispatcher, progressSink](
               Stereo2Spatial::NativePlaybackProgress const& progress)
    {
        if (!dispatcher || !progressSink)
        {
            return;
        }

        dispatcher([activeGeneration, playbackGeneration, progressSink, progress]()
                   {
                if (!activeGeneration || activeGeneration->load() != playbackGeneration)
                {
                    return;
                }

                progressSink(progress); });
    };
}

NativePlaybackCompletionCallback BuildCompletionCallback(
    std::shared_ptr<std::atomic<std::uint64_t>> const& activeGeneration,
    std::uint64_t const playbackGeneration,
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackUiDispatcher const& dispatcher,
    ShellPlaybackCompletionSink const& completionSink,
    std::function<void(ShellPlaybackDriver)> const& clearActivePlayback)
{
    return [activeGeneration, playbackGeneration, activeDriver, dispatcher, completionSink, clearActivePlayback](
               Stereo2Spatial::NativePlaybackResult const& result)
    {
        auto const deliver =
            [activeGeneration, playbackGeneration, activeDriver, completionSink, clearActivePlayback, result]()
        {
            if (!activeGeneration || activeGeneration->load() != playbackGeneration)
            {
                return;
            }

            if (clearActivePlayback)
            {
                clearActivePlayback(activeDriver);
            }

            if (completionSink)
            {
                completionSink(result);
            }
        };

        if (!dispatcher)
        {
            deliver();
            return;
        }

        dispatcher(deliver);
    };
}
} // namespace

namespace Stereo2Spatial
{
void ShellPlaybackWorkflow::StartPlayback(
    ShellPlaybackStartDecision const& decision,
    bool const simulatePlayback,
    ShellPlaybackRuntime const& runtime,
    ShellPlaybackUiDispatcher const& dispatcher,
    ShellPlaybackProgressSink const& progressSink,
    ShellPlaybackCompletionSink const& completionSink)
{
    StopInactivePlaybackServicesForReplacement(decision.driver, runtime);
    auto const generation = m_activeGeneration->fetch_add(1) + 1;
    if (simulatePlayback)
    {
        return;
    }

    auto const progressCallback =
        BuildProgressCallback(
            m_activeGeneration,
            generation,
            dispatcher,
            progressSink);
    auto const completionCallback =
        BuildCompletionCallback(
            m_activeGeneration,
            generation,
            decision.driver,
            dispatcher,
            completionSink,
            runtime.clearActivePlayback);

    switch (decision.driver)
    {
    case ShellPlaybackDriver::Native:
        if (runtime.playNative)
        {
            if (runtime.recordActivePlayback)
            {
                runtime.recordActivePlayback(decision.driver, decision.request);
            }
            try
            {
                runtime.playNative(
                    decision.request,
                    progressCallback,
                    completionCallback);
            }
            catch (...)
            {
                if (runtime.clearActivePlayback)
                {
                    runtime.clearActivePlayback(decision.driver);
                }

                throw;
            }
        }
        break;
    case ShellPlaybackDriver::WindowsMedia:
        if (runtime.playManaged)
        {
            if (runtime.recordActivePlayback)
            {
                runtime.recordActivePlayback(decision.driver, decision.request);
            }
            try
            {
                runtime.playManaged(
                    decision.request,
                    progressCallback,
                    completionCallback);
            }
            catch (...)
            {
                if (runtime.clearActivePlayback)
                {
                    runtime.clearActivePlayback(decision.driver);
                }

                throw;
            }
        }
        break;
    case ShellPlaybackDriver::None:
    default:
        break;
    }
}

void ShellPlaybackWorkflow::PausePlayback(
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackRuntime const& runtime) const
{
    switch (activeDriver)
    {
    case ShellPlaybackDriver::Native:
        InvokeAction(runtime.pauseNative);
        break;
    case ShellPlaybackDriver::WindowsMedia:
        InvokeAction(runtime.pauseManaged);
        break;
    case ShellPlaybackDriver::None:
    default:
        break;
    }
}

void ShellPlaybackWorkflow::ResumePlayback(
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackRuntime const& runtime) const
{
    switch (activeDriver)
    {
    case ShellPlaybackDriver::Native:
        InvokeAction(runtime.resumeNative);
        break;
    case ShellPlaybackDriver::WindowsMedia:
        InvokeAction(runtime.resumeManaged);
        break;
    case ShellPlaybackDriver::None:
    default:
        break;
    }
}

void ShellPlaybackWorkflow::StopPlayback(
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackRuntime const& runtime) const
{
    switch (activeDriver)
    {
    case ShellPlaybackDriver::Native:
        InvokeAction(runtime.stopNative);
        InvokeAction(
            [clear = runtime.clearActivePlayback]()
            {
                if (clear)
                {
                    clear(ShellPlaybackDriver::Native);
                }
            });
        break;
    case ShellPlaybackDriver::WindowsMedia:
        InvokeAction(runtime.stopManaged);
        InvokeAction(
            [clear = runtime.clearActivePlayback]()
            {
                if (clear)
                {
                    clear(ShellPlaybackDriver::WindowsMedia);
                }
            });
        break;
    case ShellPlaybackDriver::None:
    default:
        break;
    }
}

void ShellPlaybackWorkflow::SeekPlayback(
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackRuntime const& runtime,
    double const positionSeconds) const
{
    switch (activeDriver)
    {
    case ShellPlaybackDriver::Native:
        InvokeSeek(runtime.seekNative, positionSeconds);
        break;
    case ShellPlaybackDriver::WindowsMedia:
        InvokeSeek(runtime.seekManaged, positionSeconds);
        break;
    case ShellPlaybackDriver::None:
    default:
        break;
    }
}

bool ShellPlaybackWorkflow::SwapActiveComparisonSides(
    bool const comparisonActive,
    ShellPlaybackRuntime const& runtime) const
{
    if (!comparisonActive ||
        !runtime.nativeComparisonPlaybackActive ||
        !runtime.nativeComparisonPlaybackActive() ||
        !runtime.swapNativeComparisonSides)
    {
        return false;
    }

    runtime.swapNativeComparisonSides();
    return true;
}

void ShellPlaybackWorkflow::StopInactivePlaybackServicesForReplacement(
    ShellPlaybackDriver const activeDriver,
    ShellPlaybackRuntime const& runtime) const
{
    if (activeDriver != ShellPlaybackDriver::Native &&
        IsServiceActive(runtime.nativePlaying, runtime.nativePaused))
    {
        InvokeAction(runtime.stopNative);
        InvokeAction(
            [clear = runtime.clearActivePlayback]()
            {
                if (clear)
                {
                    clear(ShellPlaybackDriver::Native);
                }
            });
    }

    if (activeDriver != ShellPlaybackDriver::WindowsMedia &&
        IsServiceActive(runtime.managedPlaying, runtime.managedPaused))
    {
        InvokeAction(runtime.stopManaged);
        InvokeAction(
            [clear = runtime.clearActivePlayback]()
            {
                if (clear)
                {
                    clear(ShellPlaybackDriver::WindowsMedia);
                }
            });
    }
}
} // namespace Stereo2Spatial
