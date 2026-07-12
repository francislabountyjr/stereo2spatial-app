#include "TestSupport.h"

#include "Workers/GenerationWorkerProtocol.h"

#include <CppUnitTest.h>

#include <Windows.h>

#include <chrono>
#include <string>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ScopedHandle
{
    explicit ScopedHandle(HANDLE handle) noexcept
        : value(handle)
    {
    }

    ~ScopedHandle()
    {
        if (value != nullptr && value != INVALID_HANDLE_VALUE)
        {
            ::CloseHandle(value);
        }
    }

    ScopedHandle(ScopedHandle const&) = delete;
    ScopedHandle& operator=(ScopedHandle const&) = delete;

    HANDLE value = nullptr;
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(GenerationWorkerProtocolTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(NativeGenerationPayloadsRoundTripDeterministically)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageFramingRoundTripsOverPipe)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageReadHonorsIdleTimeout)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageReadRejectsOversizedPayloads)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageReadTimesOutWhileWaitingForPayloadBody)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageReadReturnsNulloptWhenPeerShutsDownMidPayload)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(GenerationWorkerMessageReadReturnsNulloptWhenWriterDisconnects)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(NativeGenerationPayloadsRoundTripDeterministically){
                                                                                                NativeGenerationRequest request;
request.bundlePath = L"E:\\Models\\Stereo2Spatial";
request.inputAudioPath = L"E:\\Music\\album\\track.wav";
request.hrtfAssetPath = L"E:\\Hrtf\\Included";
request.existingSpatialArtifactPath = L"E:\\Output\\spatial_714.wav";
request.outputRoot = L"E:\\Output";
request.devicePreference = "cuda";
request.solver = "heun";
request.samplingOrder = "window_major";
request.mixStyle = std::vector<float>{0.0F, 0.25F, 0.5F, 0.75F, 1.0F};
request.mixStyleLabel = "Balanced";
request.regenerateSpatialArtifact = true;
request.writeBinauralArtifact = false;
request.deleteSpatialArtifactAfterBinaural = true;
request.solverSteps = 72;
request.seed = 9001;

auto const roundTrippedRequest = DeserializeNativeGenerationRequestPayload(
    SerializeNativeGenerationRequestPayload(request));
Assert::AreEqual(request.bundlePath.native().c_str(), roundTrippedRequest.bundlePath.native().c_str());
Assert::AreEqual(request.inputAudioPath.native().c_str(), roundTrippedRequest.inputAudioPath.native().c_str());
Assert::AreEqual(request.hrtfAssetPath.native().c_str(), roundTrippedRequest.hrtfAssetPath.native().c_str());
Assert::AreEqual(
    request.existingSpatialArtifactPath.native().c_str(),
    roundTrippedRequest.existingSpatialArtifactPath.native().c_str());
Assert::AreEqual(request.outputRoot.native().c_str(), roundTrippedRequest.outputRoot.native().c_str());
Assert::IsTrue(request.devicePreference == roundTrippedRequest.devicePreference);
Assert::IsTrue(request.solver == roundTrippedRequest.solver);
Assert::IsTrue(request.samplingOrder == roundTrippedRequest.samplingOrder);
Assert::IsTrue(roundTrippedRequest.mixStyle.has_value());
Assert::IsTrue(*request.mixStyle == *roundTrippedRequest.mixStyle);
Assert::IsTrue(request.mixStyleLabel == roundTrippedRequest.mixStyleLabel);
Assert::IsTrue(roundTrippedRequest.regenerateSpatialArtifact);
Assert::IsFalse(roundTrippedRequest.writeBinauralArtifact);
Assert::IsTrue(roundTrippedRequest.deleteSpatialArtifactAfterBinaural);
Assert::AreEqual(request.solverSteps, roundTrippedRequest.solverSteps);
Assert::AreEqual(request.seed, roundTrippedRequest.seed);

auto legacyRequestPayload = SerializeNativeGenerationRequestPayload(request);
legacyRequestPayload.erase("mix_style");
legacyRequestPayload.erase("mix_style_label");
auto const legacyRequest = DeserializeNativeGenerationRequestPayload(legacyRequestPayload);
Assert::IsFalse(legacyRequest.mixStyle.has_value());
Assert::IsTrue(legacyRequest.mixStyleLabel.empty());

NativeGenerationResult result;
result.canonicalBundlePath = request.bundlePath;
result.canonicalInputAudioPath = request.inputAudioPath;
result.canonicalOutputRoot = request.outputRoot;
result.canonicalDevice = "cuda:0";
result.spatialComputeDType = "float16";
result.earVaeComputeDType = "float32";
result.cudaBFloat16Supported = true;
result.sampleRate = 48000;
result.inputChannelCount = 2;
result.inputFrameCount = 123456;
result.inputDurationSeconds = 12.3;
result.outputChannelCount = 12;
result.outputFrameCount = 654321;
result.outputDurationSeconds = 13.6;
result.spatialArtifactPath = L"E:\\Output\\spatial_714.wav";
result.binauralArtifactPath = L"E:\\Output\\binaural.wav";
result.binauralArtifactSkipped = false;
result.spatialArtifactReused = true;
result.noOp = false;
result.warnings = {"warn-a", "warn-b"};

auto const roundTrippedResult = DeserializeNativeGenerationResultPayload(
    SerializeNativeGenerationResultPayload(result));
Assert::IsTrue(result.canonicalDevice == roundTrippedResult.canonicalDevice);
Assert::IsTrue(result.spatialComputeDType == roundTrippedResult.spatialComputeDType);
Assert::IsTrue(result.earVaeComputeDType == roundTrippedResult.earVaeComputeDType);
Assert::IsTrue(roundTrippedResult.cudaBFloat16Supported);
Assert::AreEqual(result.outputFrameCount, roundTrippedResult.outputFrameCount);
Assert::AreEqual(result.binauralArtifactPath.native().c_str(), roundTrippedResult.binauralArtifactPath.native().c_str());
Assert::IsTrue(roundTrippedResult.spatialArtifactReused);
Assert::AreEqual(2, static_cast<int>(roundTrippedResult.warnings.size()));
Assert::IsTrue(roundTrippedResult.warnings[0] == "warn-a");

NativeGenerationModelResidency residency;
residency.loaded = true;
residency.canonicalBundlePath = request.bundlePath;
residency.canonicalDevice = "cuda:0";
residency.spatialComputeDType = "float16";
residency.earVaeComputeDType = "float32";

auto const roundTrippedResidency = DeserializeNativeGenerationResidencyPayload(
    SerializeNativeGenerationResidencyPayload(residency));
Assert::IsTrue(roundTrippedResidency.loaded);
Assert::IsTrue(residency.canonicalDevice == roundTrippedResidency.canonicalDevice);
Assert::AreEqual(
    residency.canonicalBundlePath.native().c_str(),
    roundTrippedResidency.canonicalBundlePath.native().c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(GenerationWorkerMessageFramingRoundTripsOverPipe)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);

    auto const message = SerializeGenerationWorkerHello();
    Assert::IsTrue(TryWriteGenerationWorkerMessage(writePipe.value, message));

    auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value);
    Assert::IsTrue(readMessage.has_value());
    Assert::IsTrue(readMessage->at("message_type").get<std::string>() == "hello");
    Assert::AreEqual(
        static_cast<int>(kGenerationWorkerProtocolVersion),
        readMessage->at("protocol_version").get<int>());
}

TEST_METHOD(GenerationWorkerMessageReadHonorsIdleTimeout)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);

    GenerationWorkerReadOptions options;
    options.idleTimeout = std::chrono::milliseconds(75);
    options.timeoutMessage = "Timed out waiting for a test protocol message.";

    auto const startedAt = std::chrono::steady_clock::now();
    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value, options);
                (void)readMessage; });
    auto const elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startedAt);
    Assert::IsTrue(elapsed < std::chrono::seconds(2));
}

TEST_METHOD(GenerationWorkerMessageReadRejectsOversizedPayloads)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);

    uint32_t oversizedPayloadLength = 1024;
    DWORD bytesWritten = 0;
    Assert::IsTrue(
        ::WriteFile(
            writePipe.value,
            &oversizedPayloadLength,
            sizeof(oversizedPayloadLength),
            &bytesWritten,
            nullptr) != FALSE);

    GenerationWorkerReadOptions options;
    options.maxPayloadBytes = 32;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value, options);
                (void)readMessage; });
}

TEST_METHOD(GenerationWorkerMessageReadTimesOutWhileWaitingForPayloadBody)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);

    std::string const partialPayload = "{\"message_type\":\"hello\"";
    auto const payloadLength =
        static_cast<uint32_t>(partialPayload.size() + 8);

    DWORD bytesWritten = 0;
    Assert::IsTrue(
        ::WriteFile(
            writePipe.value,
            &payloadLength,
            sizeof(payloadLength),
            &bytesWritten,
            nullptr) != FALSE);
    Assert::IsTrue(
        ::WriteFile(
            writePipe.value,
            partialPayload.data(),
            static_cast<DWORD>(partialPayload.size()),
            &bytesWritten,
            nullptr) != FALSE);

    GenerationWorkerReadOptions options;
    options.idleTimeout = std::chrono::milliseconds(75);
    options.timeoutMessage = "Timed out waiting for the payload body.";

    auto const startedAt = std::chrono::steady_clock::now();
    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value, options);
                (void)readMessage; });
    auto const elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startedAt);
    Assert::IsTrue(elapsed < std::chrono::seconds(2));
}

TEST_METHOD(GenerationWorkerMessageReadReturnsNulloptWhenPeerShutsDownMidPayload)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);
    ScopedHandle shutdownEvent(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
    Assert::IsTrue(shutdownEvent.value != nullptr);

    std::string const partialPayload = "{\"message_type\":\"hello\"";
    auto const payloadLength =
        static_cast<uint32_t>(partialPayload.size() + 16);

    DWORD bytesWritten = 0;
    Assert::IsTrue(
        ::WriteFile(
            writePipe.value,
            &payloadLength,
            sizeof(payloadLength),
            &bytesWritten,
            nullptr) != FALSE);
    Assert::IsTrue(
        ::WriteFile(
            writePipe.value,
            partialPayload.data(),
            static_cast<DWORD>(partialPayload.size()),
            &bytesWritten,
            nullptr) != FALSE);

    std::thread shutdownThread(
        [&writePipe, &shutdownEvent]()
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            ::CloseHandle(writePipe.value);
            writePipe.value = nullptr;
            ::SetEvent(shutdownEvent.value);
        });

    GenerationWorkerReadOptions options;
    options.idleTimeout = std::chrono::seconds(5);
    options.processHandle = shutdownEvent.value;

    auto const startedAt = std::chrono::steady_clock::now();
    auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value, options);
    auto const elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startedAt);

    shutdownThread.join();

    Assert::IsFalse(readMessage.has_value());
    Assert::IsTrue(elapsed < std::chrono::seconds(2));
}

TEST_METHOD(GenerationWorkerMessageReadReturnsNulloptWhenWriterDisconnects)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);

    HANDLE readHandle = nullptr;
    HANDLE writeHandle = nullptr;
    Assert::IsTrue(
        ::CreatePipe(&readHandle, &writeHandle, &securityAttributes, 0) != FALSE);

    ScopedHandle readPipe(readHandle);
    ScopedHandle writePipe(writeHandle);

    ::CloseHandle(writePipe.value);
    writePipe.value = nullptr;

    auto const readMessage = TryReadGenerationWorkerMessage(readPipe.value);
    Assert::IsFalse(readMessage.has_value());
}
}
;
}
