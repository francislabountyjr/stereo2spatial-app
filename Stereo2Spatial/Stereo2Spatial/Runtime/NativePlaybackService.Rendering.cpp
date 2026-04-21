#include "pch.h"

#include "NativePlaybackService.Execution.h"

namespace Stereo2Spatial::NativePlaybackDetail
{
bool TryAdjustSpatialQuantum(
    s2s::windows_audio::SpatialBedStream const& stream,
    std::string const& errorMessage,
    uint32_t& quantumFrames)
{
    if (errorMessage != kSpatialFramesPerBufferExceededError)
    {
        return false;
    }

    auto const updatedQuantum = stream.FramesPerBuffer();
    if (updatedQuantum == 0 || updatedQuantum >= quantumFrames)
    {
        return false;
    }

    quantumFrames = updatedQuantum;
    return true;
}

namespace
{
bool RenderSpatialOnce(
    PreparedPlaybackAudio const& audio,
    int64_t const startFrame,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    auto const sourceChannelOrder =
        s2s::windows_audio::WaveExtensibleChannelNamesForLayout(audio.layout);
    auto const spatialChannelOrder =
        s2s::windows_audio::ChannelNamesForLayout(audio.layout);
    auto const reorderedInterleaved = ProjectInterleavedChannels(
        audio.interleavedSamples,
        audio.frameCount,
        sourceChannelOrder,
        spatialChannelOrder);
    auto const planarAudio = MakePlanarAudio(
        reorderedInterleaved,
        audio.frameCount,
        spatialChannelOrder.size());

    s2s::windows_audio::SpatialBedStream stream;
    if (!stream.Open({audio.layout, AudioCategory_Movie}, errorMessage))
    {
        return false;
    }

    result.backend = "spatial_sound";
    result.layout = s2s::windows_audio::ToString(audio.layout);
    result.usedBackendFallback = false;

    auto quantumFrames = std::max<uint32_t>(1u, stream.FramesPerBuffer());
    auto const channelCount = static_cast<std::size_t>(stream.ChannelCount());
    auto const totalFrames = static_cast<int64_t>(audio.frameCount);
    auto frameOffset = static_cast<std::size_t>(ClampPlaybackFrame(startFrame, totalFrames));
    ProgressGate progressGate;
    MaybeEmitTransportProgress(
        progressCallback,
        progressGate,
        result.backend,
        result.layout,
        sessionKind,
        comparisonRouteId,
        static_cast<int64_t>(frameOffset),
        totalFrames,
        audio.sampleRate,
        true);

    while (frameOffset < audio.frameCount)
    {
        if (stopRequested.load())
        {
            stream.Close();
            result.stopped = true;
            result.playbackPositionFrames = static_cast<int64_t>(frameOffset);
            result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, audio.sampleRate);
            return true;
        }

        auto const framesToRender = static_cast<uint32_t>(
            std::min<std::size_t>(quantumFrames, audio.frameCount - frameOffset));

        std::vector<float const*> channelPlanes;
        channelPlanes.reserve(channelCount);
        auto const gain = ResolvePlaybackGain(volumeProvider);
        std::vector<float> scaledPlanarChunk;
        if (IsUnityGain(gain))
        {
            for (std::size_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
            {
                channelPlanes.push_back(
                    planarAudio.data() +
                    channelIndex * audio.frameCount +
                    frameOffset);
            }
        }
        else
        {
            scaledPlanarChunk.resize(channelCount * framesToRender, 0.0f);
            for (std::size_t channelIndex = 0; channelIndex < channelCount; ++channelIndex)
            {
                auto const* source =
                    planarAudio.data() +
                    channelIndex * audio.frameCount +
                    frameOffset;
                auto* destination =
                    scaledPlanarChunk.data() +
                    channelIndex * framesToRender;
                for (uint32_t frameIndex = 0; frameIndex < framesToRender; ++frameIndex)
                {
                    destination[frameIndex] = source[frameIndex] * gain;
                }
                channelPlanes.push_back(destination);
            }
        }

        auto const endOfStream = frameOffset + framesToRender >= audio.frameCount;
        if (!stream.RenderPass(channelPlanes, framesToRender, endOfStream, errorMessage))
        {
            if (TryAdjustSpatialQuantum(stream, errorMessage, quantumFrames))
            {
                continue;
            }

            stream.Close();
            return false;
        }

        auto const nextFrameOffset = static_cast<int64_t>(frameOffset + framesToRender);
        quantumFrames = std::max<uint32_t>(1u, stream.FramesPerBuffer());
        result.playbackPositionFrames = nextFrameOffset;
        result.playbackPositionSeconds = FramesToPlaybackSeconds(nextFrameOffset, audio.sampleRate);
        MaybeEmitTransportProgress(
            progressCallback,
            progressGate,
            result.backend,
            result.layout,
            sessionKind,
            comparisonRouteId,
            nextFrameOffset,
            totalFrames,
            audio.sampleRate);
        frameOffset += framesToRender;
    }

    result.playbackPositionFrames = totalFrames;
    result.playbackPositionSeconds = audio.durationSeconds;
    stream.Close();
    return true;
}

bool RenderSpatialWithRecovery(
    PreparedPlaybackAudio const& audio,
    int64_t const startFrame,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        errorMessage.clear();
        if (RenderSpatialOnce(
                audio,
                startFrame,
                stopRequested,
                progressCallback,
                volumeProvider,
                sessionKind,
                comparisonRouteId,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || !IsRecoverableAudioError(errorMessage) || attempt == 1)
        {
            return false;
        }

        EmitProgress(
            progressCallback,
            "Rebuilding Spatial Stream",
            "The spatial playback stream hit an endpoint interruption. Reopening the default endpoint and retrying once.",
            "playback",
            "warning");
    }

    return false;
}

bool RenderWasapiOnce(
    PreparedPlaybackAudio const& audio,
    int64_t const startFrame,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    auto const selection =
        s2s::windows_audio::SelectBestSharedEndpoint(audio.layout, audio.sampleRate);
    if (!selection.found)
    {
        errorMessage = selection.probe.error.empty()
                           ? "No compatible WASAPI shared-mode endpoint was found."
                           : selection.probe.error;
        return false;
    }

    auto const projectedInterleaved = ProjectInterleavedChannels(
        audio.interleavedSamples,
        audio.frameCount,
        s2s::windows_audio::WaveExtensibleChannelNamesForLayout(audio.layout),
        s2s::windows_audio::WaveExtensibleChannelNamesForLayout(selection.selectedLayout));

    auto const renderChannelCount = static_cast<std::size_t>(
        s2s::windows_audio::WaveExtensibleChannelNamesForLayout(selection.selectedLayout).size());
    auto const renderFrameCount = projectedInterleaved.size() / renderChannelCount;

    s2s::windows_audio::WasapiSharedStream stream;
    if (!stream.Open(selection.selectedLayout, audio.sampleRate, errorMessage))
    {
        return false;
    }

    result.backend = "wasapi_shared";
    result.layout = s2s::windows_audio::ToString(selection.selectedLayout);
    result.usedBackendFallback = selection.selectedLayout != audio.layout;

    auto const chunkFrames = std::max<uint32_t>(stream.BufferFrameCount(), 512u);
    auto const totalFrames = static_cast<int64_t>(renderFrameCount);
    std::size_t framesWritten = static_cast<std::size_t>(ClampPlaybackFrame(startFrame, totalFrames));
    std::vector<float> scaledChunk;
    ProgressGate progressGate;
    MaybeEmitTransportProgress(
        progressCallback,
        progressGate,
        result.backend,
        result.layout,
        sessionKind,
        comparisonRouteId,
        static_cast<int64_t>(framesWritten),
        totalFrames,
        audio.sampleRate,
        true);

    while (framesWritten < renderFrameCount)
    {
        if (stopRequested.load())
        {
            stream.Close();
            result.stopped = true;
            result.playbackPositionFrames = static_cast<int64_t>(framesWritten);
            result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, audio.sampleRate);
            return true;
        }

        auto const framesToWrite = static_cast<uint32_t>(
            std::min<std::size_t>(chunkFrames, renderFrameCount - framesWritten));
        auto const* source =
            projectedInterleaved.data() + framesWritten * renderChannelCount;
        auto const gain = ResolvePlaybackGain(volumeProvider);
        if (!IsUnityGain(gain))
        {
            auto const sampleCount = static_cast<std::size_t>(framesToWrite) * renderChannelCount;
            scaledChunk.resize(sampleCount);
            for (std::size_t sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
            {
                scaledChunk[sampleIndex] = source[sampleIndex] * gain;
            }
            source = scaledChunk.data();
        }
        if (!stream.RenderInterleaved(source, framesToWrite, errorMessage))
        {
            stream.Close();
            return false;
        }
        framesWritten += framesToWrite;

        result.playbackPositionFrames = static_cast<int64_t>(framesWritten);
        result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, audio.sampleRate);
        MaybeEmitTransportProgress(
            progressCallback,
            progressGate,
            result.backend,
            result.layout,
            sessionKind,
            comparisonRouteId,
            result.playbackPositionFrames,
            totalFrames,
            audio.sampleRate);
    }

    result.playbackPositionFrames = totalFrames;
    result.playbackPositionSeconds = audio.durationSeconds;
    stream.Close();
    return true;
}

bool RenderWasapiWithRecovery(
    PreparedPlaybackAudio const& audio,
    int64_t const startFrame,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        errorMessage.clear();
        if (RenderWasapiOnce(
                audio,
                startFrame,
                stopRequested,
                progressCallback,
                volumeProvider,
                sessionKind,
                comparisonRouteId,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || !IsRecoverableAudioError(errorMessage) || attempt == 1)
        {
            return false;
        }

        EmitProgress(
            progressCallback,
            "Rebuilding WASAPI Stream",
            "The shared-mode playback stream hit an endpoint interruption. Reopening the default endpoint and retrying once.",
            "playback",
            "warning");
    }

    return false;
}

bool RenderComparisonSpatialOnce(
    PreparedComparisonPlayback const& comparison,
    int64_t const startFrame,
    std::string const& defaultRouteId,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    std::string const& sessionKind,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    s2s::windows_audio::SpatialBedStream stream;
    if (!stream.Open({s2s::windows_audio::BedLayout::kStereo, AudioCategory_Movie}, errorMessage))
    {
        return false;
    }

    result.backend = "spatial_sound";
    result.layout = "stereo";
    result.usedBackendFallback = false;

    auto quantumFrames = std::max<uint32_t>(1u, stream.FramesPerBuffer());
    auto const totalFrames = static_cast<int64_t>(comparison.totalFrameCount);
    auto frameOffset = static_cast<std::size_t>(ClampPlaybackFrame(startFrame, totalFrames));
    std::vector<float> leftChannel;
    std::vector<float> rightChannel;
    ProgressGate progressGate;
    MaybeEmitTransportProgress(
        progressCallback,
        progressGate,
        result.backend,
        result.layout,
        sessionKind,
        defaultRouteId,
        static_cast<int64_t>(frameOffset),
        totalFrames,
        comparison.sampleRate,
        true);

    while (frameOffset < comparison.totalFrameCount)
    {
        if (stopRequested.load())
        {
            stream.Close();
            result.stopped = true;
            result.playbackPositionFrames = static_cast<int64_t>(frameOffset);
            result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, comparison.sampleRate);
            return true;
        }

        auto const framesToRender = static_cast<uint32_t>(
            std::min<std::size_t>(quantumFrames, comparison.totalFrameCount - frameOffset));

        BuildComparisonChunk(
            comparison,
            CurrentComparisonRoute(comparisonRouteProvider, defaultRouteId),
            frameOffset,
            framesToRender,
            leftChannel,
            rightChannel);
        auto const gain = ResolvePlaybackGain(volumeProvider);
        auto const comparisonChannelGains =
            ResolveComparisonChannelGains(comparisonChannelVolumeProvider);
        ApplyGainInPlace(leftChannel, gain * comparisonChannelGains.first);
        ApplyGainInPlace(rightChannel, gain * comparisonChannelGains.second);

        std::vector<float const*> channelPlanes = {
            leftChannel.data(),
            rightChannel.data(),
        };
        auto const endOfStream = frameOffset + framesToRender >= comparison.totalFrameCount;
        if (!stream.RenderPass(channelPlanes, framesToRender, endOfStream, errorMessage))
        {
            if (TryAdjustSpatialQuantum(stream, errorMessage, quantumFrames))
            {
                continue;
            }

            stream.Close();
            return false;
        }

        auto const nextFrameOffset = static_cast<int64_t>(frameOffset + framesToRender);
        quantumFrames = std::max<uint32_t>(1u, stream.FramesPerBuffer());
        result.playbackPositionFrames = nextFrameOffset;
        result.playbackPositionSeconds = FramesToPlaybackSeconds(nextFrameOffset, comparison.sampleRate);
        MaybeEmitTransportProgress(
            progressCallback,
            progressGate,
            result.backend,
            result.layout,
            sessionKind,
            ToComparisonRouteId(CurrentComparisonRoute(comparisonRouteProvider, defaultRouteId)),
            nextFrameOffset,
            totalFrames,
            comparison.sampleRate);
        frameOffset += framesToRender;
    }

    result.playbackPositionFrames = totalFrames;
    result.playbackPositionSeconds = comparison.durationSeconds;
    stream.Close();
    return true;
}

bool RenderComparisonSpatialWithRecovery(
    PreparedComparisonPlayback const& comparison,
    int64_t const startFrame,
    std::string const& defaultRouteId,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    std::string const& sessionKind,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        errorMessage.clear();
        if (RenderComparisonSpatialOnce(
                comparison,
                startFrame,
                defaultRouteId,
                comparisonRouteProvider,
                stopRequested,
                progressCallback,
                volumeProvider,
                comparisonChannelVolumeProvider,
                sessionKind,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || !IsRecoverableAudioError(errorMessage) || attempt == 1)
        {
            return false;
        }

        EmitProgress(
            progressCallback,
            "Rebuilding Spatial Stream",
            "The spatial playback stream hit an endpoint interruption. Reopening the default endpoint and retrying once.",
            "playback",
            "warning");
    }

    return false;
}

bool RenderComparisonWasapiOnce(
    PreparedComparisonPlayback const& comparison,
    int64_t const startFrame,
    std::string const& defaultRouteId,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    std::string const& sessionKind,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    auto const selection =
        s2s::windows_audio::SelectBestSharedEndpoint(
            s2s::windows_audio::BedLayout::kStereo,
            comparison.sampleRate);
    if (!selection.found)
    {
        errorMessage = selection.probe.error.empty()
                           ? "No compatible WASAPI shared-mode endpoint was found."
                           : selection.probe.error;
        return false;
    }

    s2s::windows_audio::WasapiSharedStream stream;
    if (!stream.Open(selection.selectedLayout, comparison.sampleRate, errorMessage))
    {
        return false;
    }

    result.backend = "wasapi_shared";
    result.layout = s2s::windows_audio::ToString(selection.selectedLayout);
    result.usedBackendFallback = selection.selectedLayout != s2s::windows_audio::BedLayout::kStereo;

    auto const chunkFrames = std::max<uint32_t>(stream.BufferFrameCount(), 512u);
    auto const targetChannelOrder =
        s2s::windows_audio::WaveExtensibleChannelNamesForLayout(selection.selectedLayout);
    std::vector<float> leftChannel;
    std::vector<float> rightChannel;
    std::vector<float> stereoInterleaved;
    auto const totalFrames = static_cast<int64_t>(comparison.totalFrameCount);
    std::size_t frameOffset = static_cast<std::size_t>(ClampPlaybackFrame(startFrame, totalFrames));
    ProgressGate progressGate;
    MaybeEmitTransportProgress(
        progressCallback,
        progressGate,
        result.backend,
        result.layout,
        sessionKind,
        defaultRouteId,
        static_cast<int64_t>(frameOffset),
        totalFrames,
        comparison.sampleRate,
        true);
    while (frameOffset < comparison.totalFrameCount)
    {
        if (stopRequested.load())
        {
            stream.Close();
            result.stopped = true;
            result.playbackPositionFrames = static_cast<int64_t>(frameOffset);
            result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, comparison.sampleRate);
            return true;
        }

        auto const framesToWrite = static_cast<uint32_t>(
            std::min<std::size_t>(chunkFrames, comparison.totalFrameCount - frameOffset));

        BuildComparisonChunk(
            comparison,
            CurrentComparisonRoute(comparisonRouteProvider, defaultRouteId),
            frameOffset,
            framesToWrite,
            leftChannel,
            rightChannel);

        stereoInterleaved.clear();
        stereoInterleaved.reserve(static_cast<std::size_t>(framesToWrite) * 2);
        for (uint32_t frameIndex = 0; frameIndex < framesToWrite; ++frameIndex)
        {
            stereoInterleaved.push_back(leftChannel[frameIndex]);
            stereoInterleaved.push_back(rightChannel[frameIndex]);
        }
        auto const masterGain = ResolvePlaybackGain(volumeProvider);
        auto const comparisonChannelGains =
            ResolveComparisonChannelGains(comparisonChannelVolumeProvider);
        for (uint32_t frameIndex = 0; frameIndex < framesToWrite; ++frameIndex)
        {
            auto const leftIndex = static_cast<std::size_t>(frameIndex) * 2;
            auto const rightIndex = leftIndex + 1;
            stereoInterleaved[leftIndex] *= masterGain * comparisonChannelGains.first;
            stereoInterleaved[rightIndex] *= masterGain * comparisonChannelGains.second;
        }

        auto const projectedInterleaved = ProjectInterleavedChannels(
            stereoInterleaved,
            framesToWrite,
            s2s::windows_audio::WaveExtensibleChannelNamesForLayout(s2s::windows_audio::BedLayout::kStereo),
            targetChannelOrder);
        if (!stream.RenderInterleaved(projectedInterleaved.data(), framesToWrite, errorMessage))
        {
            stream.Close();
            return false;
        }

        frameOffset += framesToWrite;
        result.playbackPositionFrames = static_cast<int64_t>(frameOffset);
        result.playbackPositionSeconds = FramesToPlaybackSeconds(result.playbackPositionFrames, comparison.sampleRate);
        MaybeEmitTransportProgress(
            progressCallback,
            progressGate,
            result.backend,
            result.layout,
            sessionKind,
            ToComparisonRouteId(CurrentComparisonRoute(comparisonRouteProvider, defaultRouteId)),
            result.playbackPositionFrames,
            totalFrames,
            comparison.sampleRate);
    }

    result.playbackPositionFrames = totalFrames;
    result.playbackPositionSeconds = comparison.durationSeconds;
    stream.Close();
    return true;
}

bool RenderComparisonWasapiWithRecovery(
    PreparedComparisonPlayback const& comparison,
    int64_t const startFrame,
    std::string const& defaultRouteId,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    std::string const& sessionKind,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        errorMessage.clear();
        if (RenderComparisonWasapiOnce(
                comparison,
                startFrame,
                defaultRouteId,
                comparisonRouteProvider,
                stopRequested,
                progressCallback,
                volumeProvider,
                comparisonChannelVolumeProvider,
                sessionKind,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || !IsRecoverableAudioError(errorMessage) || attempt == 1)
        {
            return false;
        }

        EmitProgress(
            progressCallback,
            "Rebuilding WASAPI Stream",
            "The shared-mode playback stream hit an endpoint interruption. Reopening the default endpoint and retrying once.",
            "playback",
            "warning");
    }

    return false;
}
} // namespace

bool RenderPreparedPlaybackAudio(
    PreparedPlaybackAudio const& audio,
    int64_t const startFrame,
    std::string const& sessionKind,
    std::string const& comparisonRouteId,
    std::string const& preferredBackend,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    auto const spatialPreferred =
        preferredBackend == "spatial" ||
        (preferredBackend == "auto" && audio.layout == s2s::windows_audio::BedLayout::k7_1_4);

    if (preferredBackend == "wasapi")
    {
        return RenderWasapiWithRecovery(
            audio,
            startFrame,
            stopRequested,
            progressCallback,
            volumeProvider,
            sessionKind,
            comparisonRouteId,
            result,
            errorMessage);
    }

    if (spatialPreferred)
    {
        if (RenderSpatialWithRecovery(
                audio,
                startFrame,
                stopRequested,
                progressCallback,
                volumeProvider,
                sessionKind,
                comparisonRouteId,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || preferredBackend == "spatial")
        {
            return false;
        }

        auto const spatialError = errorMessage;
        if (RenderWasapiWithRecovery(
                audio,
                startFrame,
                stopRequested,
                progressCallback,
                volumeProvider,
                sessionKind,
                comparisonRouteId,
                result,
                errorMessage))
        {
            result.usedBackendFallback = true;
            AppendWarning(
                result,
                "Spatial Sound playback was unavailable and fell back to WASAPI: " + spatialError);
            return true;
        }

        errorMessage =
            "Spatial Sound failed: " + spatialError +
            " | WASAPI shared-mode failed: " + errorMessage;
        return false;
    }

    return RenderWasapiWithRecovery(
        audio,
        startFrame,
        stopRequested,
        progressCallback,
        volumeProvider,
        sessionKind,
        comparisonRouteId,
        result,
        errorMessage);
}

bool RenderPreparedComparisonPlayback(
    PreparedComparisonPlayback const& comparison,
    int64_t const startFrame,
    std::string const& defaultRouteId,
    std::string const& sessionKind,
    std::string const& preferredBackend,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider,
    NativePlaybackResult& result,
    std::string& errorMessage)
{
    auto const spatialPreferred =
        preferredBackend == "spatial" ||
        preferredBackend == "auto";

    if (preferredBackend == "wasapi")
    {
        return RenderComparisonWasapiWithRecovery(
            comparison,
            startFrame,
            defaultRouteId,
            comparisonRouteProvider,
            stopRequested,
            progressCallback,
            volumeProvider,
            comparisonChannelVolumeProvider,
            sessionKind,
            result,
            errorMessage);
    }

    if (spatialPreferred)
    {
        if (RenderComparisonSpatialWithRecovery(
                comparison,
                startFrame,
                defaultRouteId,
                comparisonRouteProvider,
                stopRequested,
                progressCallback,
                volumeProvider,
                comparisonChannelVolumeProvider,
                sessionKind,
                result,
                errorMessage))
        {
            return true;
        }

        if (result.stopped || preferredBackend == "spatial")
        {
            return false;
        }

        auto const spatialError = errorMessage;
        if (RenderComparisonWasapiWithRecovery(
                comparison,
                startFrame,
                defaultRouteId,
                comparisonRouteProvider,
                stopRequested,
                progressCallback,
                volumeProvider,
                comparisonChannelVolumeProvider,
                sessionKind,
                result,
                errorMessage))
        {
            result.usedBackendFallback = true;
            AppendWarning(
                result,
                "Spatial Sound playback was unavailable and fell back to WASAPI: " + spatialError);
            return true;
        }

        errorMessage =
            "Spatial Sound failed: " + spatialError +
            " | WASAPI shared-mode failed: " + errorMessage;
        return false;
    }

    return RenderComparisonWasapiWithRecovery(
        comparison,
        startFrame,
        defaultRouteId,
        comparisonRouteProvider,
        stopRequested,
        progressCallback,
        volumeProvider,
        comparisonChannelVolumeProvider,
        sessionKind,
        result,
        errorMessage);
}
} // namespace Stereo2Spatial::NativePlaybackDetail
