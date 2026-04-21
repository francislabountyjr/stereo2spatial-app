#include "TestSupport.h"

#include "Runtime/NativeGenerationRequestContract.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <fstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

void WritePlaceholderFile(fs::path const& path)
{
    fs::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream << "placeholder";
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(NativeGenerationRequestContractTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsCanonicalizesSafeLayouts)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsOutputRootsInsideBundle)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsExistingSpatialArtifactsInsideBundle)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsRelativeOutputRoots)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsOutputsOutsideManagedSidecarLayout)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsInputsOutsideOwningLibraryRoot)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveNativeGenerationRequestPathsRejectsExistingSpatialArtifactsOutsideOutputRoot)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ResolveNativeGenerationRequestPathsCanonicalizesSafeLayouts){
                                                                                                TemporaryDirectory temp(L"native_generation_request_contract");
auto const bundleRoot = temp.Path() / L"Bundle";
auto const libraryRoot = temp.Path() / L"Library";
auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";
auto const outputRoot = libraryRoot / L".stereo2spatial" / L"Session01";
auto const existingSpatialArtifactPath = outputRoot / L"spatial_714.wav";

fs::create_directories(bundleRoot);
WritePlaceholderFile(inputAudioPath);
WritePlaceholderFile(existingSpatialArtifactPath);

NativeGenerationRequest request;
request.bundlePath = bundleRoot;
request.inputAudioPath = inputAudioPath;
request.existingSpatialArtifactPath = existingSpatialArtifactPath;
request.outputRoot = outputRoot;

auto const resolved = ResolveNativeGenerationRequestPaths(request);
Assert::AreEqual(
    fs::weakly_canonical(bundleRoot).native().c_str(),
    resolved.canonicalBundlePath.native().c_str());
Assert::AreEqual(
    fs::weakly_canonical(inputAudioPath).native().c_str(),
    resolved.canonicalInputAudioPath.native().c_str());
Assert::AreEqual(
    fs::absolute(outputRoot).lexically_normal().native().c_str(),
    resolved.canonicalOutputRoot.native().c_str());
Assert::AreEqual(
    fs::weakly_canonical(existingSpatialArtifactPath).native().c_str(),
    resolved.canonicalExistingSpatialArtifactPath.native().c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsOutputRootsInsideBundle)
{
    TemporaryDirectory temp(L"native_generation_request_output_inside_bundle");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(inputAudioPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = inputAudioPath;
    request.outputRoot = bundleRoot / L"Outputs";

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsExistingSpatialArtifactsInsideBundle)
{
    TemporaryDirectory temp(L"native_generation_request_existing_inside_bundle");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";
    auto const existingSpatialArtifactPath = bundleRoot / L"spatial_714.wav";
    auto const outputRoot = libraryRoot / L".stereo2spatial" / L"Session01";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(inputAudioPath);
    WritePlaceholderFile(existingSpatialArtifactPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = inputAudioPath;
    request.existingSpatialArtifactPath = existingSpatialArtifactPath;
    request.outputRoot = outputRoot;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsRelativeOutputRoots)
{
    TemporaryDirectory temp(L"native_generation_request_relative_output");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(inputAudioPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = inputAudioPath;
    request.outputRoot = fs::path(L".stereo2spatial") / L"Session01";

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsOutputsOutsideManagedSidecarLayout)
{
    TemporaryDirectory temp(L"native_generation_request_unmanaged_output");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(inputAudioPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = inputAudioPath;
    request.outputRoot = libraryRoot / L"Outputs" / L"Session01";

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsInputsOutsideOwningLibraryRoot)
{
    TemporaryDirectory temp(L"native_generation_request_external_input");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const externalInputPath = temp.Path() / L"Elsewhere" / L"track.wav";
    auto const outputRoot = libraryRoot / L".stereo2spatial" / L"Session01";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(externalInputPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = externalInputPath;
    request.outputRoot = outputRoot;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}

TEST_METHOD(ResolveNativeGenerationRequestPathsRejectsExistingSpatialArtifactsOutsideOutputRoot)
{
    TemporaryDirectory temp(L"native_generation_request_existing_outside_output");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const libraryRoot = temp.Path() / L"Library";
    auto const inputAudioPath = libraryRoot / L"Album" / L"track.wav";
    auto const outputRoot = libraryRoot / L".stereo2spatial" / L"Session01";
    auto const existingSpatialArtifactPath =
        libraryRoot / L".stereo2spatial" / L"SiblingSession" / L"spatial_714.wav";

    fs::create_directories(bundleRoot);
    WritePlaceholderFile(inputAudioPath);
    WritePlaceholderFile(existingSpatialArtifactPath);

    NativeGenerationRequest request;
    request.bundlePath = bundleRoot;
    request.inputAudioPath = inputAudioPath;
    request.existingSpatialArtifactPath = existingSpatialArtifactPath;
    request.outputRoot = outputRoot;

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const resolved = ResolveNativeGenerationRequestPaths(request);
                (void)resolved; });
}
}
;
}
