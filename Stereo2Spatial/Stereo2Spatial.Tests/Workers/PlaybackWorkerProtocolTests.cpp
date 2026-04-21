#include "Workers/PlaybackWorkerProtocol.h"
#include "Runtime/NativePlaybackRequestContract.h"

#include <CppUnitTest.h>

#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PlaybackWorkerProtocolTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(NativePlaybackPayloadsRoundTripDeterministically)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SerializePlaybackWorkerHelloDeclaresProtocolVersion)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(NativePlaybackPayloadsRoundTripDeterministically){
                                    NativePlaybackRequest request;
request.audioPath = L"E:\\Output\\spatial.wav";
request.comparisonSourceAudioPath = L"E:\\Music\\source.wav";
request.comparisonBinauralAudioPath = L"E:\\Output\\binaural.wav";
request.comparisonRouteId = std::string(NativePlaybackComparisonRouteIdToken(
    NativePlaybackComparisonRouteId::BinauralLeftSourceRight));
request.preferredBackend = "spatial_audio";
request.targetSampleRate = 48000;
request.startFrame = 2048;

auto const roundTrippedRequest = DeserializeNativePlaybackRequestPayload(
    SerializeNativePlaybackRequestPayload(request));
Assert::AreEqual(request.audioPath.native().c_str(), roundTrippedRequest.audioPath.native().c_str());
Assert::AreEqual(
    request.comparisonSourceAudioPath.native().c_str(),
    roundTrippedRequest.comparisonSourceAudioPath.native().c_str());
Assert::AreEqual(
    request.comparisonBinauralAudioPath.native().c_str(),
    roundTrippedRequest.comparisonBinauralAudioPath.native().c_str());
Assert::IsTrue(request.comparisonRouteId == roundTrippedRequest.comparisonRouteId);
Assert::IsTrue(request.preferredBackend == roundTrippedRequest.preferredBackend);
Assert::AreEqual(request.targetSampleRate, roundTrippedRequest.targetSampleRate);
Assert::AreEqual(request.startFrame, roundTrippedRequest.startFrame);

NativePlaybackProgress progress;
progress.headline = "Playback Progress";
progress.detail = "Rendering.";
progress.phase = "playback";
progress.severity = "info";
progress.transportState = std::string(NativePlaybackTransportStateToken(
    NativePlaybackTransportState::Playing));
progress.backend = "spatial_audio";
progress.layout = "7.1.4";
progress.sessionKind = NativePlaybackSessionKindToken(
    NativePlaybackSessionKind::Artifact);
progress.comparisonRouteId = std::string(NativePlaybackComparisonRouteIdToken(
    NativePlaybackComparisonRouteId::SourceLeftBinauralRight));
progress.sampleRate = 48000;
progress.positionFrames = 1000;
progress.durationFrames = 96000;
progress.positionSeconds = 0.5;
progress.durationSeconds = 48.0;
progress.canPause = true;
progress.canResume = false;
progress.canSeek = true;
progress.canStop = true;

auto const roundTrippedProgress = DeserializeNativePlaybackProgressPayload(
    SerializeNativePlaybackProgressPayload(progress));
Assert::IsTrue(progress.headline == roundTrippedProgress.headline);
Assert::IsTrue(progress.transportState == roundTrippedProgress.transportState);
Assert::IsTrue(progress.backend == roundTrippedProgress.backend);
Assert::AreEqual(progress.positionFrames, roundTrippedProgress.positionFrames);
Assert::AreEqual(progress.durationSeconds, roundTrippedProgress.durationSeconds, 0.001);
Assert::IsTrue(roundTrippedProgress.canPause);
Assert::IsTrue(roundTrippedProgress.canSeek);

NativePlaybackResult result;
result.canonicalAudioPath = L"E:\\Output\\spatial.wav";
result.backend = "spatial_audio";
result.layout = "7.1.4";
result.sessionKind = NativePlaybackSessionKindToken(
    NativePlaybackSessionKind::SourceBinauralCompare);
result.comparisonRouteId = std::string(NativePlaybackComparisonRouteIdToken(
    NativePlaybackComparisonRouteId::SourceLeftBinauralRight));
result.usedBackendFallback = true;
result.stopped = false;
result.sampleRate = 48000;
result.channelCount = 12;
result.frameCount = 123456;
result.playbackPositionFrames = 8192;
result.durationSeconds = 23.4;
result.playbackPositionSeconds = 1.7;
result.warnings = {"warn-a", "warn-b"};

auto const roundTrippedResult = DeserializeNativePlaybackResultPayload(
    SerializeNativePlaybackResultPayload(result));
Assert::AreEqual(
    result.canonicalAudioPath.native().c_str(),
    roundTrippedResult.canonicalAudioPath.native().c_str());
Assert::IsTrue(result.backend == roundTrippedResult.backend);
Assert::IsTrue(result.layout == roundTrippedResult.layout);
Assert::IsTrue(result.sessionKind == roundTrippedResult.sessionKind);
Assert::IsTrue(roundTrippedResult.usedBackendFallback);
Assert::AreEqual(result.frameCount, roundTrippedResult.frameCount);
Assert::AreEqual(result.playbackPositionSeconds, roundTrippedResult.playbackPositionSeconds, 0.001);
Assert::AreEqual(2, static_cast<int>(roundTrippedResult.warnings.size()));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SerializePlaybackWorkerHelloDeclaresProtocolVersion)
{
    auto const hello = SerializePlaybackWorkerHello();

    Assert::IsTrue(
        hello.at("message_type").get<std::string>() ==
        PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Hello));
    Assert::AreEqual(
        static_cast<int>(kPlaybackWorkerProtocolVersion),
        hello.at("protocol_version").get<int>());
}
}
;
}
