#include "TestSupport.h"

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssets.Internal.h"
#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/Models/ApprovedModelCatalogItem.h"

#include <CppUnitTest.h>

#include <Windows.h>
#include <bcrypt.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#pragma comment(lib, "bcrypt.lib")

namespace
{
namespace fs = std::filesystem;

Stereo2Spatial::HuggingFaceRepositorySnapshot MakeManagedBundleSnapshot(fs::path const& bundleRoot)
{
    Stereo2Spatial::HuggingFaceRepositorySnapshot snapshot;
    snapshot.repositoryType = Stereo2Spatial::HuggingFaceRepositoryType::Model;
    snapshot.repoId = L"stereo2spatial/recommended";
    snapshot.revision = L"fe6683ab883474fabd38e83cbbdd6f72fbf5c903";
    snapshot.resolvedRevision = snapshot.revision;
    snapshot.files = {
        {L"config.json", static_cast<uint64_t>(fs::file_size(bundleRoot / L"config.json"))},
        {L"model.safetensors", static_cast<uint64_t>(fs::file_size(bundleRoot / L"model.safetensors"))},
        {L"vae/ear_vae_v2.json", static_cast<uint64_t>(fs::file_size(bundleRoot / L"vae" / L"ear_vae_v2.json"))},
        {L"vae/ear_vae_v2_48k.pyt", static_cast<uint64_t>(fs::file_size(bundleRoot / L"vae" / L"ear_vae_v2_48k.pyt"))},
    };
    return snapshot;
}

std::wstring ComputeFileSha256(fs::path const& path)
{
    BCRYPT_ALG_HANDLE rawAlgorithm = nullptr;
    Assert::AreEqual(
        static_cast<NTSTATUS>(0),
        ::BCryptOpenAlgorithmProvider(&rawAlgorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0));
    auto closeAlgorithm =
        [](BCRYPT_ALG_HANDLE handle) noexcept
    {
        if (handle != nullptr)
        {
            ::BCryptCloseAlgorithmProvider(handle, 0);
        }
    };
    std::unique_ptr<std::remove_pointer_t<BCRYPT_ALG_HANDLE>, decltype(closeAlgorithm)> algorithm(
        rawAlgorithm,
        closeAlgorithm);

    DWORD hashObjectSize = 0;
    DWORD bytesWritten = 0;
    Assert::AreEqual(
        static_cast<NTSTATUS>(0),
        ::BCryptGetProperty(
            algorithm.get(),
            BCRYPT_OBJECT_LENGTH,
            reinterpret_cast<PUCHAR>(&hashObjectSize),
            sizeof(hashObjectSize),
            &bytesWritten,
            0));

    DWORD hashSize = 0;
    Assert::AreEqual(
        static_cast<NTSTATUS>(0),
        ::BCryptGetProperty(
            algorithm.get(),
            BCRYPT_HASH_LENGTH,
            reinterpret_cast<PUCHAR>(&hashSize),
            sizeof(hashSize),
            &bytesWritten,
            0));

    std::vector<uint8_t> hashObject(hashObjectSize);
    BCRYPT_HASH_HANDLE rawHash = nullptr;
    Assert::AreEqual(
        static_cast<NTSTATUS>(0),
        ::BCryptCreateHash(
            algorithm.get(),
            &rawHash,
            hashObject.data(),
            hashObjectSize,
            nullptr,
            0,
            0));
    auto destroyHash =
        [](BCRYPT_HASH_HANDLE handle) noexcept
    {
        if (handle != nullptr)
        {
            ::BCryptDestroyHash(handle);
        }
    };
    std::unique_ptr<std::remove_pointer_t<BCRYPT_HASH_HANDLE>, decltype(destroyHash)> hash(
        rawHash,
        destroyHash);

    std::ifstream stream(path, std::ios::binary);
    Assert::IsTrue(static_cast<bool>(stream));

    std::vector<char> buffer(64 * 1024);
    while (stream)
    {
        stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto const chunkSize = stream.gcount();
        if (chunkSize <= 0)
        {
            break;
        }

        Assert::AreEqual(
            static_cast<NTSTATUS>(0),
            ::BCryptHashData(
                hash.get(),
                reinterpret_cast<PUCHAR>(buffer.data()),
                static_cast<ULONG>(chunkSize),
                0));
    }
    Assert::IsTrue(stream.eof());

    std::vector<uint8_t> digest(hashSize);
    Assert::AreEqual(
        static_cast<NTSTATUS>(0),
        ::BCryptFinishHash(hash.get(), digest.data(), hashSize, 0));

    static constexpr std::array<wchar_t, 16> kHexDigits{
        L'0',
        L'1',
        L'2',
        L'3',
        L'4',
        L'5',
        L'6',
        L'7',
        L'8',
        L'9',
        L'a',
        L'b',
        L'c',
        L'd',
        L'e',
        L'f',
    };
    std::wstring hex;
    hex.resize(digest.size() * 2);
    size_t writeIndex = 0;
    for (auto const byte : digest)
    {
        hex[writeIndex++] = kHexDigits[(byte >> 4) & 0x0F];
        hex[writeIndex++] = kHexDigits[byte & 0x0F];
    }

    return hex;
}

Stereo2Spatial::ApprovedHuggingFaceBundlePolicy BuildApprovedPolicyForBundle(
    Stereo2Spatial::HuggingFaceRepositorySnapshot const& snapshot,
    fs::path const& bundleRoot)
{
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
    policy.repoId = snapshot.repoId;
    policy.requestedRevision = snapshot.revision;
    policy.resolvedRevision = snapshot.resolvedRevision;
    for (auto const& file : snapshot.files)
    {
        auto const relativePath = Stereo2Spatial::NormalizeHuggingFaceRelativePath(file.relativePath);
        auto const absolutePath = bundleRoot / relativePath;
        policy.files.push_back({
            relativePath.generic_wstring(),
            ComputeFileSha256(absolutePath),
            static_cast<uint64_t>(fs::file_size(absolutePath)),
        });
    }

    return policy;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellGenerationAssetsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SelectedModelStateAndProgressSummariesStayDeterministic)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(CanToggleModelResidencyRequiresValidatedModelUnlessAlreadyLoaded)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(SelectedHrtfSummaryAndImportWorkflowHonorManagedAssetsRules)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(HrtfImportRejectsOversizedMetadataPayloads)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(BundledDefaultHrtfSelectionRepairsMissingOrInvalidSelection)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ImportLocalModelBundleValidatesAndCanonicalizes)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(RecommendedModelDownloadReusesExistingApprovedInstall)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(PrepareManagedModelDownloadStagingRootBypassesBlockedStagingEntry)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()
                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(RecommendedModelDownloadSkipsDriftedApprovedInstall)
                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(RecommendedModelDownloadRemovesAbandonedStagingBeforeStartingNewDownload)
                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(RecommendedModelDownloadFailsFastWhenDiskHeadroomIsInsufficient)
                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(ModelResidencyRevalidatesBundleBeforeLoading)
                                                                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                    END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecutionWorkflowsSurfaceOperationResultsDeterministically)
                                                                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(CatalogModelDownloadRoutesSelectedPolicyAndRejectsUnavailableEntries)
                                                                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                                TEST_METHOD(SelectedModelStateAndProgressSummariesStayDeterministic){
                                                                                                                                                                                    ::Stereo2Spatial::ShellSelectedModelDetails selectedModel{
                                                                                                                                                                                        .title = L"Stereo2Spatial Base",
                                                                                                                                                                                        .status = L"Validated",
                                                                                                                                                                                        .pathText = L"E:\\Models\\Stereo2Spatial Base",
                                                                                                                                                                                        .capabilitySummary = L"V2 \u00b7 Headphone audio",
                                                                                                                                                                                        .directBinaural = true,
                                                                                                                                                                                    };
::Stereo2Spatial::ShellGenerationAssetsUiState state;
state.selectedModelPath = selectedModel.pathText;
state.loadedRuntimeModelPath = selectedModel.pathText;
state.downloadRecommendedModelInFlight = true;

Assert::AreEqual(
    L"Stereo2Spatial Base - Loaded\nV2 \u00b7 Headphone audio",
    ::Stereo2Spatial::BuildSelectedModelSummary(state, selectedModel).c_str());
state.loadedRuntimeModelPath.clear();
Assert::AreEqual(
    L"Stereo2Spatial Base - Ready\nV2 \u00b7 Headphone audio",
    ::Stereo2Spatial::BuildSelectedModelSummary(state, selectedModel).c_str());
state.loadedRuntimeModelPath = selectedModel.pathText;
Assert::AreEqual(
    L"No model selected.",
    ::Stereo2Spatial::BuildSelectedModelSummary(state, std::nullopt).c_str());
Assert::IsTrue(::Stereo2Spatial::IsStageOperationInFlight(state));
Assert::IsFalse(::Stereo2Spatial::CanDownloadRecommendedModel(state));
Assert::AreEqual(
    L"Unload model",
    ::Stereo2Spatial::BuildModelResidencyButtonLabel(state).c_str());

auto const summary = ::Stereo2Spatial::FormatHuggingFaceDownloadProgress({
    .headline = L"Downloading model",
    .detail = L"Downloading model files...",
    .completedFileCount = 2,
    .totalFileCount = 5,
});
Assert::AreEqual(
    L"Downloading model files... (2 of 5)",
    summary.c_str());
auto const completionSummary = ::Stereo2Spatial::FormatHuggingFaceDownloadProgress({
    .headline = L"Downloading model",
    .detail = L"Download complete. Checking the model...",
    .completedFileCount = 5,
    .totalFileCount = 5,
});
Assert::AreEqual(
    L"Download complete. Checking the model... (5 of 5)",
    completionSummary.c_str());

auto const waveformItem =
    winrt::make<winrt::Stereo2Spatial::implementation::ModelInventoryItem>(
        L"Waveform",
        L"Validated bundle",
        L"Validated",
        L"E:\\Models\\Waveform",
        L"Stereo2Spatial model",
        true,
        winrt::Stereo2Spatial::ModelArchitecture::Waveform,
        winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural,
        false,
        2,
        24000,
        L"binaural",
        10);
Assert::AreEqual(L"V2", waveformItem.ArchitectureLabel().c_str());
Assert::AreEqual(L"Headphone audio", waveformItem.OutputLabel().c_str());
Assert::AreEqual(
    L"V2 \u00b7 Headphone audio \u00b7 Sound styles available",
    waveformItem.CapabilitySummary().c_str());
Assert::IsTrue(waveformItem.SupportsMixStyleConditioning());
Assert::AreEqual(10, waveformItem.MixStyleDim());
Assert::IsFalse(waveformItem.UsesHrtf());
auto const projectedDetails = ::Stereo2Spatial::BuildShellSelectedModelDetails(waveformItem);
Assert::IsTrue(projectedDetails.has_value());
Assert::IsTrue(projectedDetails->directBinaural);

auto const legacyItem =
    winrt::make<winrt::Stereo2Spatial::implementation::ModelInventoryItem>(
        L"Legacy",
        L"Validated bundle",
        L"Validated",
        L"E:\\Models\\Legacy",
        L"Stereo2Spatial model",
        true,
        winrt::Stereo2Spatial::ModelArchitecture::LegacyVae,
        winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout,
        true,
        12,
        48000,
        L"7.1.4");
Assert::AreEqual(L"V1", legacyItem.ArchitectureLabel().c_str());
Assert::AreEqual(L"7.1.4 surround + headphone audio", legacyItem.OutputLabel().c_str());
Assert::AreEqual(L"No sound styles", legacyItem.MixStyleCapabilityLabel().c_str());
Assert::IsFalse(legacyItem.SupportsMixStyleConditioning());
Assert::IsTrue(legacyItem.UsesHrtf());

auto const unavailableV2 =
    winrt::make<winrt::Stereo2Spatial::implementation::ApprovedModelCatalogItem>(
        L"stereo2spatial-v2",
        L"Stereo2Spatial V2",
        winrt::Stereo2Spatial::ModelArchitecture::Waveform,
        winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural,
        false);
Assert::AreEqual(L"stereo2spatial-v2", unavailableV2.ModelId().c_str());
Assert::AreEqual(
    L"V2 \u00b7 Headphone audio \u00b7 Not available yet",
    unavailableV2.CatalogSummary().c_str());
Assert::IsFalse(unavailableV2.IsAvailable());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(CanToggleModelResidencyRequiresValidatedModelUnlessAlreadyLoaded)
{
    ::Stereo2Spatial::ShellGenerationAssetsUiState state;
    state.selectedModelPath = L"E:\\Models\\Stereo2Spatial";

    Assert::IsFalse(
        ::Stereo2Spatial::CanToggleSelectedModelResidency(
            state,
            ::Stereo2Spatial::ShellSelectedModelDetails{
                .title = L"Stereo2Spatial",
                .status = L"Incomplete",
                .pathText = state.selectedModelPath,
            }));

    Assert::IsTrue(
        ::Stereo2Spatial::CanToggleSelectedModelResidency(
            state,
            ::Stereo2Spatial::ShellSelectedModelDetails{
                .title = L"Stereo2Spatial",
                .status = L"Validated",
                .pathText = state.selectedModelPath,
            }));

    state.loadedRuntimeModelPath = L"e:/models/stereo2spatial";
    state.modelResidencyOperationInFlight = true;
    Assert::IsTrue(
        ::Stereo2Spatial::CanToggleSelectedModelResidency(
            {.selectedModelPath = state.selectedModelPath, .loadedRuntimeModelPath = state.loadedRuntimeModelPath},
            std::nullopt));
    Assert::AreEqual(
        L"Unloading...",
        ::Stereo2Spatial::BuildModelResidencyButtonLabel(state).c_str());

    state.libraryQueueWorkerInFlight = true;
    Assert::IsFalse(
        ::Stereo2Spatial::CanToggleSelectedModelResidency(
            state,
            ::Stereo2Spatial::ShellSelectedModelDetails{
                .title = L"Stereo2Spatial",
                .status = L"Validated",
                .pathText = state.selectedModelPath,
            }));
}

TEST_METHOD(SelectedHrtfSummaryAndImportWorkflowHonorManagedAssetsRules)
{
    TemporaryDirectory temp(L"shell_generation_assets_hrtf");
    auto const managedRoot = temp.Path() / L"HrtfAssets";
    auto const outsideFolder = temp.Path() / L"CustomHrtf";
    auto const managedFolder = managedRoot / L"Bundled";
    auto const invalidFolder = temp.Path() / L"InvalidHrtf";
    fs::create_directories(outsideFolder);
    fs::create_directories(managedFolder);
    fs::create_directories(invalidFolder);
    EnsureFile(outsideFolder / L"metadata.json", "{}");
    EnsureFile(outsideFolder / L"hrtf_bank.safetensors");
    EnsureFile(outsideFolder / L"notes.txt", "ignore me");
    EnsureFile(outsideFolder / L"nested" / L"junk.bin", "ignore me too");
    EnsureFile(managedFolder / L"metadata.json", "{}");
    EnsureFile(managedFolder / L"hrtf_bank.safetensors");

    auto const copied = ::Stereo2Spatial::ImportHrtfFolder(outsideFolder, managedRoot);
    Assert::IsTrue(copied.copiedIntoManagedRoot);
    Assert::AreEqual(L"CustomHrtf", copied.displayName.c_str());
    Assert::IsTrue(fs::exists(fs::path(copied.importedHrtfPath)));
    Assert::IsFalse(fs::exists(fs::path(copied.importedHrtfPath) / L"notes.txt"));
    Assert::IsFalse(fs::exists(fs::path(copied.importedHrtfPath) / L"nested"));
    Assert::IsFalse(fs::exists(managedRoot / L"CustomHrtf.staging"));

    auto const reused = ::Stereo2Spatial::ImportHrtfFolder(managedFolder, managedRoot);
    Assert::IsFalse(reused.copiedIntoManagedRoot);
    Assert::AreEqual(
        managedFolder.lexically_normal().native().c_str(),
        reused.importedHrtfPath.c_str());

    auto const bundledFolder = temp.Path() / L"hrir_l2702_714";
    fs::create_directories(bundledFolder);
    EnsureFile(bundledFolder / L"metadata.json", "{}");
    EnsureFile(bundledFolder / L"hrtf_bank.safetensors");
    Assert::AreEqual(
        L"Included HRTF",
        ::Stereo2Spatial::BuildSelectedHrtfSummary(bundledFolder.native()).c_str());
    Assert::AreEqual(
        L"HRTF folder invalid",
        ::Stereo2Spatial::BuildSelectedHrtfSummary(invalidFolder.native()).c_str());
    Assert::AreEqual(
        L"HRTF folder missing",
        ::Stereo2Spatial::BuildSelectedHrtfSummary((temp.Path() / L"MissingHrtf").native()).c_str());
    Assert::AreEqual(
        L"Binaural off",
        ::Stereo2Spatial::BuildSelectedHrtfSummary({}).c_str());

    auto failed = false;
    try
    {
        (void)::Stereo2Spatial::ImportHrtfFolder(invalidFolder, managedRoot);
    }
    catch (std::exception const&)
    {
        failed = true;
    }

    Assert::IsTrue(failed, L"Invalid HRTF folders should be rejected.");
}

TEST_METHOD(HrtfImportRejectsOversizedMetadataPayloads)
{
    TemporaryDirectory temp(L"shell_generation_assets_hrtf_limits");
    auto const managedRoot = temp.Path() / L"HrtfAssets";
    auto const oversizedFolder = temp.Path() / L"OversizedHrtf";
    fs::create_directories(oversizedFolder);
    EnsureFile(oversizedFolder / L"metadata.json", std::string((1024 * 1024) + 1, 'x'));
    EnsureFile(oversizedFolder / L"hrtf_bank.safetensors");

    auto threw = false;
    try
    {
        (void)::Stereo2Spatial::ImportHrtfFolder(oversizedFolder, managedRoot);
    }
    catch (std::exception const&)
    {
        threw = true;
    }

    Assert::IsTrue(threw, L"HRTF imports should reject oversized metadata payloads.");
}

TEST_METHOD(BundledDefaultHrtfSelectionRepairsMissingOrInvalidSelection)
{
    TemporaryDirectory temp(L"shell_generation_assets_default_hrtf");
    auto const installedRoot = temp.Path() / L"InstalledRoot";
    auto const bundledRoot = installedRoot / L"BundledHrtf" / L"hrir_l2702_714";
    auto const invalidSelectedRoot = temp.Path() / L"BrokenHrtf";
    fs::create_directories(bundledRoot);
    fs::create_directories(invalidSelectedRoot);
    EnsureFile(bundledRoot / L"metadata.json", "{}");
    EnsureFile(bundledRoot / L"hrtf_bank.safetensors");

    std::wstring persistedSelection;
    auto const repairedSelection = ::Stereo2Spatial::EnsureBundledDefaultHrtfSelection(
        invalidSelectedRoot.native(),
        installedRoot,
        [&](std::wstring_view const selectedHrtfPath)
        {
            persistedSelection = std::wstring(selectedHrtfPath);
        });
    Assert::IsTrue(repairedSelection.changed);
    Assert::AreEqual(
        bundledRoot.lexically_normal().native().c_str(),
        repairedSelection.selectedHrtfPath.c_str());
    Assert::AreEqual(
        bundledRoot.lexically_normal().native().c_str(),
        persistedSelection.c_str());

    auto const unchangedSelection = ::Stereo2Spatial::EnsureBundledDefaultHrtfSelection(
        repairedSelection.selectedHrtfPath,
        installedRoot);
    Assert::IsFalse(unchangedSelection.changed);
    Assert::AreEqual(
        repairedSelection.selectedHrtfPath.c_str(),
        unchangedSelection.selectedHrtfPath.c_str());

    auto const missingBundledSelection = ::Stereo2Spatial::EnsureBundledDefaultHrtfSelection(
        {},
        temp.Path() / L"MissingInstallRoot");
    Assert::IsFalse(missingBundledSelection.changed);
    Assert::IsTrue(missingBundledSelection.selectedHrtfPath.empty());
}

TEST_METHOD(ImportLocalModelBundleValidatesAndCanonicalizes)
{
    TemporaryDirectory temp(L"shell_generation_assets_model");
    auto const readyBundle = temp.Path() / L"ReadyBundle";
    auto const invalidBundle = temp.Path() / L"InvalidBundle";
    EnsureValidModelBundle(readyBundle);
    fs::create_directories(invalidBundle);

    auto const imported = ::Stereo2Spatial::ImportLocalModelBundle(readyBundle);
    Assert::AreEqual(L"ReadyBundle", imported.displayName.c_str());
    Assert::IsTrue(
        fs::path(imported.selectedModelPath).lexically_normal() == readyBundle.lexically_normal(),
        L"Imported model path should resolve to the validated bundle root.");

    auto failed = false;
    try
    {
        (void)::Stereo2Spatial::ImportLocalModelBundle(invalidBundle);
    }
    catch (std::exception const&)
    {
        failed = true;
    }

    Assert::IsTrue(failed, L"Invalid model folders should be rejected.");
}

TEST_METHOD(RecommendedModelDownloadReusesExistingApprovedInstall)
{
    TemporaryDirectory temp(L"shell_generation_assets_reuse");
    auto const modelsRoot = temp.Path() / L"Models";
    auto const existingBundle = modelsRoot / L"recommended_bundle";
    EnsureValidModelBundle(existingBundle);
    auto const snapshot = MakeManagedBundleSnapshot(existingBundle);
    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, existingBundle);
    ::Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
        snapshot,
        existingBundle,
        &approvedPolicy);

    bool downloaderCalled = false;
    auto const downloaded = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        modelsRoot,
        {},
        {},
        [approvedPolicy]()
        {
            return approvedPolicy;
        },
        [&downloaderCalled](
            fs::path const&,
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            downloaderCalled = true;
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{};
        });

    Assert::IsFalse(downloaderCalled);
    Assert::IsTrue(downloaded.errorSummary.empty());
    Assert::IsTrue(downloaded.reusedExistingInstall);
    Assert::AreEqual(L"stereo2spatial/recommended", downloaded.repoId.c_str());
    Assert::AreEqual(
        approvedPolicy.resolvedRevision.c_str(),
        downloaded.resolvedRevision.c_str());
    Assert::AreEqual(L"recommended", downloaded.displayName.c_str());
    auto normalizedDownloadedPath = fs::path(downloaded.downloadedFolderPath).lexically_normal();
    normalizedDownloadedPath.make_preferred();
    auto normalizedExistingPath = fs::weakly_canonical(existingBundle).lexically_normal();
    normalizedExistingPath.make_preferred();
    Assert::AreEqual(
        normalizedExistingPath.native().c_str(),
        normalizedDownloadedPath.native().c_str(),
        L"Reused installs should resolve to the existing managed bundle path.");
}

TEST_METHOD(IsManagedDownloadStagingNameRecognizesFallbackSuffixes)
{
    Assert::IsTrue(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1.download"));
    Assert::IsTrue(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1.download.2"));
    Assert::IsTrue(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1.download.17"));
    Assert::IsFalse(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1.download.tmp"));
    Assert::IsFalse(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1.download."));
    Assert::IsFalse(
        ::Stereo2Spatial::Detail::ShellGenerationAssets::IsManagedDownloadStagingName(
            L"stereo2spatial-v1download.2"));
}

TEST_METHOD(PrepareManagedModelDownloadStagingRootBypassesBlockedStagingEntry)
{
    TemporaryDirectory temp(L"shell_generation_assets_blocked_download_staging");
    auto const modelsRoot = temp.Path() / L"Models";
    fs::create_directories(modelsRoot);

    auto const blockedStagingPath = modelsRoot / L"stereo2spatial-v1.download";
    EnsureFile(blockedStagingPath, "blocked");

    auto const blockedHandle = ::CreateFileW(
        blockedStagingPath.c_str(),
        GENERIC_READ,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    Assert::IsTrue(blockedHandle != INVALID_HANDLE_VALUE);

    auto const stagingRoot =
        ::Stereo2Spatial::Detail::ShellGenerationAssets::PrepareManagedModelDownloadStagingRoot(
            modelsRoot,
            L"stereo2spatial-v1");

    Assert::AreEqual(
        (modelsRoot / L"stereo2spatial-v1.download.2").native().c_str(),
        stagingRoot.native().c_str());
    Assert::IsTrue(fs::exists(blockedStagingPath));

    ::CloseHandle(blockedHandle);
}

TEST_METHOD(RecommendedModelDownloadSkipsDriftedApprovedInstall)
{
    TemporaryDirectory temp(L"shell_generation_assets_reuse_drift");
    auto const modelsRoot = temp.Path() / L"Models";
    auto const existingBundle = modelsRoot / L"recommended_bundle";
    EnsureValidModelBundle(existingBundle);
    auto const snapshot = MakeManagedBundleSnapshot(existingBundle);
    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, existingBundle);
    ::Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
        snapshot,
        existingBundle,
        &approvedPolicy);

    auto const weightsPath = existingBundle / L"model.safetensors";
    std::ifstream input(weightsPath, std::ios::binary);
    Assert::IsTrue(static_cast<bool>(input));
    std::vector<char> bytes{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};
    Assert::IsFalse(bytes.empty());
    bytes.back() = bytes.back() == '\0' ? '\x01' : '\0';
    EnsureBinaryFile(
        weightsPath,
        reinterpret_cast<unsigned char const*>(bytes.data()),
        bytes.size());

    bool downloaderCalled = false;
    auto const downloaded = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        modelsRoot,
        {},
        {},
        [approvedPolicy]()
        {
            return approvedPolicy;
        },
        [&downloaderCalled, &approvedPolicy](fs::path const& root,
                                             ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy,
                                             ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
                                             ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            downloaderCalled = true;
            auto const destination = root / L"redownloaded_bundle";
            fs::create_directories(destination);
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{
                .downloadedFolderPath = destination.native(),
                .repoId = policy.repoId,
                .resolvedRevision = policy.resolvedRevision,
                .displayName = L"redownloaded_bundle",
            };
        });

    Assert::IsTrue(downloaderCalled);
    Assert::IsTrue(downloaded.errorSummary.empty());
    Assert::IsFalse(downloaded.reusedExistingInstall);
    Assert::AreEqual(L"redownloaded_bundle", downloaded.displayName.c_str());
}

TEST_METHOD(RecommendedModelDownloadRemovesAbandonedStagingBeforeStartingNewDownload)
{
    TemporaryDirectory temp(L"shell_generation_assets_cleanup");
    auto const modelsRoot = temp.Path() / L"Models";
    auto const staleDownloadRoot = modelsRoot / L"recommended.download";
    auto const staleFallbackDownloadRoot = modelsRoot / L"recommended.download.2";
    auto const keepRoot = modelsRoot / L"keep_bundle";
    fs::create_directories(staleDownloadRoot / L"nested");
    fs::create_directories(keepRoot);
    EnsureFile(staleFallbackDownloadRoot, "stale-fallback");
    EnsureFile(staleDownloadRoot / L"nested" / L"partial.bin", "partial");

    bool downloaderCalled = false;
    auto const downloaded = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        modelsRoot,
        {},
        {},
        []()
        {
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
            policy.repoId = L"stereo2spatial/recommended";
            policy.requestedRevision = L"fe6683a";
            policy.resolvedRevision = L"fe6683a";
            policy.files.push_back({
                L"model.safetensors",
                L"",
                1024,
            });
            return policy;
        },
        [&downloaderCalled, &modelsRoot, &staleDownloadRoot, &staleFallbackDownloadRoot, &keepRoot](
            fs::path const&,
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            downloaderCalled = true;
            Assert::IsFalse(
                fs::exists(staleDownloadRoot),
                L"Abandoned download staging should be removed before the downloader runs.");
            Assert::IsFalse(
                fs::exists(staleFallbackDownloadRoot),
                L"Fallback download staging entries should also be removed before the downloader runs.");
            Assert::IsTrue(
                fs::exists(keepRoot),
                L"Non-download folders should be preserved.");

            auto const destination = modelsRoot / L"recommended_bundle";
            fs::create_directories(destination);
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{
                .downloadedFolderPath = destination.native(),
                .repoId = policy.repoId,
                .resolvedRevision = policy.resolvedRevision,
                .displayName = L"recommended_bundle",
            };
        });

    Assert::IsTrue(downloaderCalled);
    Assert::IsTrue(downloaded.errorSummary.empty());
    Assert::IsFalse(fs::exists(staleDownloadRoot));
    Assert::IsFalse(fs::exists(staleFallbackDownloadRoot));
    Assert::IsTrue(fs::exists(keepRoot));
}

TEST_METHOD(ManagedAssetStagingCleanupRemovesAbandonedRootsAcrossManagedAssetDomains)
{
    TemporaryDirectory temp(L"shell_generation_assets_staging_scavenger");
    auto const modelsRoot = temp.Path() / L"Models";
    auto const hrtfAssetsRoot = temp.Path() / L"HrtfAssets";
    auto const staleDownloadRoot = modelsRoot / L"recommended.download";
    auto const staleImportRoot = hrtfAssetsRoot / L"CustomHrtf.staging";
    auto const keepModelRoot = modelsRoot / L"recommended_bundle";
    auto const keepHrtfRoot = hrtfAssetsRoot / L"CustomHrtf";
    fs::create_directories(staleDownloadRoot / L"nested");
    fs::create_directories(staleImportRoot / L"nested");
    fs::create_directories(keepModelRoot);
    fs::create_directories(keepHrtfRoot);
    EnsureFile(staleDownloadRoot / L"nested" / L"partial.bin", "partial");
    EnsureFile(staleImportRoot / L"nested" / L"metadata.json", "{}");

    auto const cleanupSummary = ::Stereo2Spatial::CleanupAbandonedManagedAssetStagingRoots(
        modelsRoot,
        hrtfAssetsRoot);

    Assert::AreEqual(static_cast<uint32_t>(1), cleanupSummary.removedDownloadRoots);
    Assert::AreEqual(static_cast<uint32_t>(1), cleanupSummary.removedStagingRoots);
    Assert::IsFalse(fs::exists(staleDownloadRoot));
    Assert::IsFalse(fs::exists(staleImportRoot));
    Assert::IsTrue(fs::exists(keepModelRoot));
    Assert::IsTrue(fs::exists(keepHrtfRoot));
}

TEST_METHOD(RecommendedModelDownloadFailsFastWhenDiskHeadroomIsInsufficient)
{
    TemporaryDirectory temp(L"shell_generation_assets_disk_headroom");
    auto const modelsRoot = temp.Path() / L"Models";

    bool downloaderCalled = false;
    auto const downloaded = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        modelsRoot,
        {},
        {},
        []()
        {
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
            policy.repoId = L"stereo2spatial/recommended";
            policy.requestedRevision = L"fe6683a";
            policy.resolvedRevision = L"fe6683a";
            policy.files.push_back({
                L"model.safetensors",
                L"",
                32ull * 1024ull * 1024ull * 1024ull * 1024ull,
            });
            return policy;
        },
        [&downloaderCalled](
            fs::path const&,
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            downloaderCalled = true;
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{};
        });

    Assert::IsFalse(downloaderCalled);
    Assert::IsTrue(
        downloaded.errorSummary.find(L"Insufficient disk space for the recommended model download.") !=
            std::wstring::npos,
        L"The execution result should surface the disk-headroom preflight failure.");
}

TEST_METHOD(ModelResidencyRevalidatesBundleBeforeLoading)
{
    TemporaryDirectory temp(L"shell_generation_assets_residency");
    auto const readyBundle = temp.Path() / L"ReadyBundle";
    EnsureValidModelBundle(readyBundle);
    fs::remove(readyBundle / L"config.json");

    bool loaded = false;
    auto const residencyResult = ::Stereo2Spatial::ExecuteModelResidencyTransition(
        {
            .selectedModelPath = readyBundle.native(),
            .loadedRuntimeModelPath = L"",
        },
        ::Stereo2Spatial::ShellSelectedModelDetails{
            .title = L"Stereo2Spatial",
            .status = L"Validated",
            .pathText = readyBundle.native(),
        },
        true,
        [&loaded](fs::path const&, std::string const&)
        {
            loaded = true;
        },
        []() {});

    Assert::IsFalse(loaded);
    Assert::IsTrue(residencyResult.successSummary.empty());
    Assert::IsTrue(
        residencyResult.errorSummary.find(L"Couldn't update model residency:") == 0,
        L"Load-time residency should surface an immediate validation failure for changed external bundles.");
}

TEST_METHOD(CatalogModelDownloadRoutesSelectedPolicyAndRejectsUnavailableEntries)
{
    TemporaryDirectory temp(L"shell_generation_assets_catalog_download");

    auto catalogLoader =
        []()
    {
        ::Stereo2Spatial::ApprovedHuggingFaceModelCatalog catalog;
        catalog.recommendedModelId = L"stereo2spatial-v2";
        catalog.models = {
            ::Stereo2Spatial::ApprovedHuggingFaceModelCatalogEntry{
                .modelId = L"stereo2spatial-v1",
                .displayName = L"Stereo2Spatial V1",
                .architecture = L"legacy_vae",
                .outputKind = L"speaker_layout",
                .available = true,
                .bundlePolicy =
                    {
                        .repoId = L"stereo2spatial/v1",
                        .requestedRevision = L"v1-revision",
                        .resolvedRevision = L"v1-revision",
                    },
            },
            ::Stereo2Spatial::ApprovedHuggingFaceModelCatalogEntry{
                .modelId = L"stereo2spatial-v2",
                .displayName = L"Stereo2Spatial V2",
                .architecture = L"waveform",
                .outputKind = L"direct_binaural",
                .available = true,
                .bundlePolicy =
                    {
                        .repoId = L"stereo2spatial/v2",
                        .requestedRevision = L"v2-revision",
                        .resolvedRevision = L"v2-revision",
                    },
            },
        };
        return catalog;
    };

    std::wstring selectedRepoId;
    auto const downloaded = ::Stereo2Spatial::ExecuteCatalogModelDownload(
        temp.Path() / L"Models",
        L"stereo2spatial-v2",
        {},
        {},
        catalogLoader,
        [&selectedRepoId](
            fs::path const& root,
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            selectedRepoId = policy.repoId;
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{
                .downloadedFolderPath = (root / L"v2").native(),
                .repoId = policy.repoId,
                .resolvedRevision = policy.resolvedRevision,
                .displayName = L"Stereo2Spatial V2",
            };
        });

    Assert::IsTrue(downloaded.errorSummary.empty());
    Assert::AreEqual(L"stereo2spatial/v2", selectedRepoId.c_str());

    auto unavailableCatalogLoader = catalogLoader;
    auto const unavailable = ::Stereo2Spatial::ExecuteCatalogModelDownload(
        temp.Path() / L"Models",
        L"stereo2spatial-v2",
        {},
        {},
        [unavailableCatalogLoader]()
        {
            auto catalog = unavailableCatalogLoader();
            catalog.models[1].available = false;
            return catalog;
        });
    Assert::AreEqual(
        L"The selected model is not available for download.",
        unavailable.errorSummary.c_str());
}

TEST_METHOD(ExecutionWorkflowsSurfaceOperationResultsDeterministically)
{
    TemporaryDirectory temp(L"shell_generation_assets_execution");
    auto const readyBundle = temp.Path() / L"ReadyBundle";
    auto const managedRoot = temp.Path() / L"HrtfAssets";
    auto const hrtfFolder = temp.Path() / L"CustomHrtf";
    EnsureValidModelBundle(readyBundle);
    fs::create_directories(hrtfFolder);
    EnsureFile(hrtfFolder / L"metadata.json", "{}");
    EnsureFile(hrtfFolder / L"hrtf_bank.safetensors");

    auto const importedModel = ::Stereo2Spatial::ExecuteLocalModelImport(readyBundle);
    Assert::IsTrue(importedModel.errorSummary.empty());
    Assert::AreEqual(L"ReadyBundle", importedModel.displayName.c_str());

    auto const importedHrtf = ::Stereo2Spatial::ExecuteHrtfImport(hrtfFolder, managedRoot);
    Assert::IsTrue(importedHrtf.errorSummary.empty());
    Assert::AreEqual(L"CustomHrtf", importedHrtf.displayName.c_str());

    auto const downloaded = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        temp.Path() / L"Models",
        {},
        {},
        []()
        {
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
            policy.repoId = L"stereo2spatial/recommended";
            policy.requestedRevision = L"fe6683a";
            policy.resolvedRevision = L"fe6683a";
            return policy;
        },
        [](fs::path const& root,
           ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy,
           ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
           ::Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
        {
            Assert::IsFalse(cancellationCallback && cancellationCallback());
            auto const destination = root / L"recommended_bundle";
            fs::create_directories(destination);
            return ::Stereo2Spatial::ShellRecommendedModelDownloadResult{
                .downloadedFolderPath = destination.native(),
                .repoId = policy.repoId,
                .resolvedRevision = policy.resolvedRevision,
                .displayName = L"recommended_bundle",
            };
        });
    Assert::IsTrue(downloaded.errorSummary.empty());
    Assert::IsFalse(downloaded.reusedExistingInstall);
    Assert::AreEqual(L"stereo2spatial/recommended", downloaded.repoId.c_str());
    Assert::AreEqual(L"recommended_bundle", downloaded.displayName.c_str());

    bool loaded = false;
    auto residencyResult = ::Stereo2Spatial::ExecuteModelResidencyTransition(
        {
            .selectedModelPath = readyBundle.native(),
            .loadedRuntimeModelPath = L"",
        },
        ::Stereo2Spatial::ShellSelectedModelDetails{
            .title = L"Stereo2Spatial",
            .status = L"Validated",
            .pathText = readyBundle.native(),
        },
        true,
        [&loaded](fs::path const&, std::string const&)
        {
            loaded = true;
        },
        []() {});
    Assert::IsTrue(residencyResult.errorSummary.empty());
    Assert::AreEqual(L"Loaded model: Stereo2Spatial.", residencyResult.successSummary.c_str());
    Assert::IsTrue(loaded);

    residencyResult = ::Stereo2Spatial::ExecuteModelResidencyTransition(
        {
            .selectedModelPath = readyBundle.native(),
            .loadedRuntimeModelPath = readyBundle.native(),
        },
        ::Stereo2Spatial::ShellSelectedModelDetails{
            .title = L"Stereo2Spatial",
            .status = L"Validated",
            .pathText = readyBundle.native(),
        },
        false,
        {},
        []() {});
    Assert::IsTrue(residencyResult.errorSummary.empty());
    Assert::AreEqual(L"Unloaded model.", residencyResult.successSummary.c_str());

    auto const failedDownload = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        temp.Path() / L"Models",
        {},
        {},
        []() -> ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy
        {
            throw std::runtime_error("policy unavailable");
        });
    Assert::AreEqual(L"Recommended model policy is unavailable.", failedDownload.errorSummary.c_str());

    auto const cancelledDownload = ::Stereo2Spatial::ExecuteRecommendedModelDownload(
        temp.Path() / L"Models",
        {},
        []()
        {
            return true;
        },
        []()
        {
            ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
            policy.repoId = L"stereo2spatial/recommended";
            policy.requestedRevision = L"fe6683a";
            policy.resolvedRevision = L"fe6683a";
            return policy;
        },
        [](fs::path const&,
           ::Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const&,
           ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
           ::Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
            -> ::Stereo2Spatial::ShellRecommendedModelDownloadResult
        {
            Assert::IsTrue(static_cast<bool>(cancellationCallback));
            Assert::IsTrue(cancellationCallback());
            throw ::Stereo2Spatial::HuggingFaceOperationCancelledException(
                "Recommended model download cancelled.");
        });
    Assert::AreEqual(
        L"Recommended model download cancelled.",
        cancelledDownload.errorSummary.c_str());
}
}
;
}
