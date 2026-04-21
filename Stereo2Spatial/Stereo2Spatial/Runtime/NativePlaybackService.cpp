#include "pch.h"

#include "NativePlaybackService.Execution.h"

namespace Stereo2Spatial::NativePlaybackDetail
{
NativePlaybackRunner& ActiveNativePlaybackRunner()
{
    static NativePlaybackRunner runner =
        [](NativePlaybackRequest const& request,
           std::atomic_bool const& stopRequested,
           NativePlaybackProgressCallback const& progressCallback,
           NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
           NativePlaybackVolumeProvider const& volumeProvider,
           NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider)
    {
        return RunNativePlayback(
            request,
            stopRequested,
            progressCallback,
            comparisonRouteProvider,
            volumeProvider,
            comparisonChannelVolumeProvider);
    };

    return runner;
}
} // namespace Stereo2Spatial::NativePlaybackDetail

namespace Stereo2Spatial
{
NativePlaybackResult RunNativePlayback(
    NativePlaybackRequest const& request,
    std::atomic_bool const& stopRequested,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackComparisonRouteProvider const& comparisonRouteProvider,
    NativePlaybackVolumeProvider const& volumeProvider,
    NativePlaybackComparisonChannelVolumeProvider const& comparisonChannelVolumeProvider)
{
    auto const resolved = ResolveNativePlaybackRequest(request);
    auto const isComparisonSession =
        resolved.sessionKind == NativePlaybackSessionKind::SourceBinauralCompare;
    auto const defaultComparisonRouteId = resolved.comparisonRouteId;

    NativePlaybackDetail::EmitProgress(
        progressCallback,
        isComparisonSession ? "Loading Comparison Session" : "Loading Playback Source",
        isComparisonSession
            ? "Decoding the selected source track and binaural artifact on the dedicated playback backend."
            : "Decoding the selected track on the dedicated playback backend.",
        "playback");

    NativePlaybackResult result;
    result.sessionKind = NativePlaybackSessionKindToken(resolved.sessionKind);

    std::optional<NativePlaybackDetail::PreparedPlaybackAudio> audio;
    std::optional<NativePlaybackDetail::PreparedComparisonPlayback> comparison;
    if (isComparisonSession)
    {
        comparison = NativePlaybackDetail::PrepareComparisonPlayback(resolved);
        result.canonicalAudioPath = comparison->canonicalSourceAudioPath;
        result.sampleRate = comparison->sampleRate;
        result.channelCount = 2;
        result.frameCount = static_cast<int64_t>(comparison->totalFrameCount);
        result.durationSeconds = comparison->durationSeconds;
        result.comparisonRouteId = defaultComparisonRouteId;
    }
    else
    {
        auto const targetSampleRate =
            resolved.targetSampleRate == 0
                ? std::optional<uint32_t>{}
                : std::optional<uint32_t>{resolved.targetSampleRate};
        audio = NativePlaybackDetail::PreparePlaybackAudio(
            resolved.canonicalAudioPath,
            "Playback audio",
            targetSampleRate);
        result.canonicalAudioPath = audio->canonicalAudioPath;
        result.sampleRate = audio->sampleRate;
        result.channelCount = audio->channelCount;
        result.frameCount = static_cast<int64_t>(audio->frameCount);
        result.durationSeconds = audio->durationSeconds;
    }

    auto const startFrame = NativePlaybackDetail::ClampPlaybackFrame(resolved.startFrame, result.frameCount);
    result.playbackPositionFrames = startFrame;
    result.playbackPositionSeconds = NativePlaybackDetail::FramesToPlaybackSeconds(startFrame, static_cast<uint32_t>(result.sampleRate));

    if (stopRequested.load())
    {
        result.stopped = true;
        return result;
    }

    NativePlaybackDetail::EmitProgress(
        progressCallback,
        "Starting Playback",
        "Opening the native Windows audio backend on a dedicated playback worker.",
        "playback");

    std::string errorMessage;
    auto const completed = isComparisonSession
                               ? NativePlaybackDetail::RenderPreparedComparisonPlayback(
                                     *comparison,
                                     startFrame,
                                     defaultComparisonRouteId,
                                     result.sessionKind,
                                     resolved.preferredBackend,
                                     comparisonRouteProvider,
                                     stopRequested,
                                     progressCallback,
                                     volumeProvider,
                                     comparisonChannelVolumeProvider,
                                     result,
                                     errorMessage)
                               : NativePlaybackDetail::RenderPreparedPlaybackAudio(
                                     *audio,
                                     startFrame,
                                     result.sessionKind,
                                     std::string{},
                                     resolved.preferredBackend,
                                     stopRequested,
                                     progressCallback,
                                     volumeProvider,
                                     result,
                                     errorMessage);

    if (!completed)
    {
        if (result.stopped)
        {
            NativePlaybackDetail::EmitProgress(
                progressCallback,
                "Playback Stopped",
                "Playback was stopped before the track reached the end.",
                "playback");
            return result;
        }

        throw std::runtime_error(errorMessage);
    }

    if (result.stopped)
    {
        NativePlaybackDetail::EmitProgress(
            progressCallback,
            "Playback Stopped",
            "Playback was stopped before the track reached the end.",
            "playback");
        return result;
    }

    if (isComparisonSession)
    {
        result.comparisonRouteId = comparisonRouteProvider
                                       ? NativePlaybackDetail::NormalizeComparisonRouteId(comparisonRouteProvider())
                                       : defaultComparisonRouteId;
    }

    NativePlaybackDetail::EmitProgress(
        progressCallback,
        "Playback Completed",
        isComparisonSession
            ? "The native playback backend finished the live source-versus-binaural comparison session."
            : "The native playback backend finished rendering the selected track.",
        "playback");
    return result;
}
} // namespace Stereo2Spatial
