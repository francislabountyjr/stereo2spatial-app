#include "TestSupport.h"

#include "Runtime/NativePlaybackRequestContract.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial::Tests
{
TEST_CLASS(NativePlaybackRequestContractTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestCanonicalizesArtifactPlayback)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestCanonicalizesComparisonPlayback)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestRejectsMixedArtifactAndComparisonPlayback)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestRejectsPartialComparisonPlayback)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestRejectsUnsupportedBackend)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestRejectsUnsupportedComparisonRoute)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativePlaybackRequestRejectsComparisonTargetSampleRateOverride)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ResolveNativePlaybackRequestCanonicalizesArtifactPlayback){
                                                                                                TemporaryDirectory temp(L"native_playback_request_contract_artifact");
auto const audioPath = temp.Path() / L"Playback" / L"artifact.wav";
EnsureFile(audioPath);

NativePlaybackRequest request;
request.audioPath = audioPath;
request.preferredBackend = "WASAPI";
request.targetSampleRate = 48000;
request.startFrame = 256;

auto const resolved = ResolveNativePlaybackRequest(request);
Assert::AreEqual(
    NativePlaybackSessionKindToken(NativePlaybackSessionKind::Artifact).c_str(),
    NativePlaybackSessionKindToken(resolved.sessionKind).c_str());
Assert::AreEqual(
    fs::weakly_canonical(audioPath).native().c_str(),
    resolved.canonicalAudioPath.native().c_str());
Assert::AreEqual(std::string("wasapi").c_str(), resolved.preferredBackend.c_str());
Assert::AreEqual(static_cast<uint32_t>(48000), resolved.targetSampleRate);
Assert::AreEqual(static_cast<int64_t>(256), resolved.startFrame);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ResolveNativePlaybackRequestCanonicalizesComparisonPlayback)
{
    TemporaryDirectory temp(L"native_playback_request_contract_comparison");
    auto const sourcePath = temp.Path() / L"Playback" / L"source.wav";
    auto const binauralPath = temp.Path() / L"Playback" / L"binaural.wav";
    EnsureFile(sourcePath);
    EnsureFile(binauralPath);

    NativePlaybackRequest request;
    request.comparisonSourceAudioPath = sourcePath;
    request.comparisonBinauralAudioPath = binauralPath;
    request.comparisonRouteId = "BINAURAL_LEFT_SOURCE_RIGHT";
    request.preferredBackend = "SPATIAL";

    auto const resolved = ResolveNativePlaybackRequest(request);
    Assert::AreEqual(
        NativePlaybackSessionKindToken(NativePlaybackSessionKind::SourceBinauralCompare).c_str(),
        NativePlaybackSessionKindToken(resolved.sessionKind).c_str());
    Assert::AreEqual(
        fs::weakly_canonical(sourcePath).native().c_str(),
        resolved.canonicalComparisonSourceAudioPath.native().c_str());
    Assert::AreEqual(
        fs::weakly_canonical(binauralPath).native().c_str(),
        resolved.canonicalComparisonBinauralAudioPath.native().c_str());
    Assert::AreEqual(
        std::string(NativePlaybackComparisonRouteIdToken(
                        NativePlaybackComparisonRouteId::BinauralLeftSourceRight))
            .c_str(),
        resolved.comparisonRouteId.c_str());
    Assert::AreEqual(
        std::string(NativePlaybackBackendIdToken(NativePlaybackBackendId::Spatial)).c_str(),
        resolved.preferredBackend.c_str());
}

TEST_METHOD(ResolveNativePlaybackRequestRejectsMixedArtifactAndComparisonPlayback)
{
    TemporaryDirectory temp(L"native_playback_request_contract_mixed");
    auto const artifactPath = temp.Path() / L"Playback" / L"artifact.wav";
    auto const sourcePath = temp.Path() / L"Playback" / L"source.wav";
    auto const binauralPath = temp.Path() / L"Playback" / L"binaural.wav";
    EnsureFile(artifactPath);
    EnsureFile(sourcePath);
    EnsureFile(binauralPath);

    NativePlaybackRequest request;
    request.audioPath = artifactPath;
    request.comparisonSourceAudioPath = sourcePath;
    request.comparisonBinauralAudioPath = binauralPath;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativePlaybackRequest(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativePlaybackRequestRejectsPartialComparisonPlayback)
{
    TemporaryDirectory temp(L"native_playback_request_contract_partial_compare");
    auto const sourcePath = temp.Path() / L"Playback" / L"source.wav";
    EnsureFile(sourcePath);

    NativePlaybackRequest request;
    request.comparisonSourceAudioPath = sourcePath;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativePlaybackRequest(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativePlaybackRequestRejectsUnsupportedBackend)
{
    TemporaryDirectory temp(L"native_playback_request_contract_invalid_backend");
    auto const audioPath = temp.Path() / L"Playback" / L"artifact.wav";
    EnsureFile(audioPath);

    NativePlaybackRequest request;
    request.audioPath = audioPath;
    request.preferredBackend = "asio";

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativePlaybackRequest(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativePlaybackRequestRejectsUnsupportedComparisonRoute)
{
    TemporaryDirectory temp(L"native_playback_request_contract_invalid_route");
    auto const sourcePath = temp.Path() / L"Playback" / L"source.wav";
    auto const binauralPath = temp.Path() / L"Playback" / L"binaural.wav";
    EnsureFile(sourcePath);
    EnsureFile(binauralPath);

    NativePlaybackRequest request;
    request.comparisonSourceAudioPath = sourcePath;
    request.comparisonBinauralAudioPath = binauralPath;
    request.comparisonRouteId = "swap_me";

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativePlaybackRequest(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativePlaybackRequestRejectsComparisonTargetSampleRateOverride)
{
    TemporaryDirectory temp(L"native_playback_request_contract_compare_rate_override");
    auto const sourcePath = temp.Path() / L"Playback" / L"source.wav";
    auto const binauralPath = temp.Path() / L"Playback" / L"binaural.wav";
    EnsureFile(sourcePath);
    EnsureFile(binauralPath);

    NativePlaybackRequest request;
    request.comparisonSourceAudioPath = sourcePath;
    request.comparisonBinauralAudioPath = binauralPath;
    request.targetSampleRate = 48000;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativePlaybackRequest(request);
                (void)resolved; });
}
}
;
}
