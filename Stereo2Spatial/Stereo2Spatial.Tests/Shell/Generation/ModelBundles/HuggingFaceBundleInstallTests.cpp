#include "TestSupport.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <CppUnitTest.h>

#include <Windows.h>
#include <bcrypt.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <unordered_map>
#include <type_traits>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#pragma comment(lib, "bcrypt.lib")

namespace
{
namespace fs = std::filesystem;

std::string ReadUtf8File(fs::path const& path)
{
    std::ifstream stream(path, std::ios::binary);
    return std::string(
        std::istreambuf_iterator<char>(stream),
        std::istreambuf_iterator<char>());
}

Stereo2Spatial::HuggingFaceRepositorySnapshot MakeSnapshot()
{
    Stereo2Spatial::HuggingFaceRepositorySnapshot snapshot;
    snapshot.repositoryType = Stereo2Spatial::HuggingFaceRepositoryType::Model;
    snapshot.repoId = L"francislabounty/stereo2spatial-v1";
    snapshot.revision = L"main";
    snapshot.resolvedRevision = L"0123456789abcdef";
    snapshot.files = {
        {L"config.json", 1},
        {L"model.safetensors", 1},
        {L"vae/ear_vae_v2.json", 1},
        {L"vae/ear_vae_v2_48k.pyt", 1},
    };
    return snapshot;
}

Stereo2Spatial::HuggingFaceRepositorySnapshot MakeSnapshotForBundle(fs::path const& bundleRoot)
{
    auto snapshot = MakeSnapshot();
    for (auto& file : snapshot.files)
    {
        auto const relativePath = Stereo2Spatial::NormalizeHuggingFaceRelativePath(file.relativePath);
        file.sizeBytes = static_cast<uint64_t>(fs::file_size(bundleRoot / relativePath));
    }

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
    Stereo2Spatial::HuggingFaceRepositorySnapshot snapshot,
    fs::path const& bundleRoot)
{
    if (snapshot.resolvedRevision.empty())
    {
        snapshot.resolvedRevision = snapshot.revision;
    }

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
TEST_CLASS(HuggingFaceBundleInstallTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(PrepareDownloadedHuggingFaceBundleForInstallWritesManifestForValidBundle)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(HuggingFaceRepositoryDisplayNameUsesRepoLeaf)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PrepareDownloadedHuggingFaceBundleForInstallEnforcesApprovedDigestPolicy)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(PrepareDownloadedHuggingFaceBundleForInstallRejectsMissingAndUnsafePaths)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(PrepareDownloadedHuggingFaceBundleForInstallRejectsDuplicateAndCollidingFileEntries)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(RecommendedHuggingFaceBundlePolicyPinsImmutableRevisionAndDigests)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildApprovedHuggingFaceDownloadSnapshotRestrictsFilesToApprovedManifest)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(BuildApprovedHuggingFaceDownloadSnapshotRejectsUnexpectedOrMissingFiles)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()
                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(BuildApprovedHuggingFaceDownloadSnapshotRejectsFileSizeMismatch)
                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ThrowIfApprovedHuggingFaceBundleInstallInvalidRejectsDriftedManagedBundle)
                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveModelBundleIdentityForQueueingUsesStableManagedInstallIdentity)
                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(HuggingFaceRepositoryIdNormalizesIdsAndRepositoryUrls)
                                                                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                    END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ApprovedHuggingFaceModelCatalogExposesV1AndUnavailableV2)
                                                                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ApprovedHuggingFaceModelCatalogSupportsDataOnlyV2Enablement)
                                                                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(HuggingFaceRequiredFileIdentitySupportsWaveformAndLegacyBundles)
                                                                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                                            TEST_METHOD(PrepareDownloadedHuggingFaceBundleForInstallWritesManifestForValidBundle){
                                                                                                                                                                                                TemporaryDirectory temp(L"huggingface_bundle_install");
auto const bundleRoot = temp.Path() / L"Bundle";
EnsureValidModelBundle(bundleRoot);

auto const snapshot = MakeSnapshotForBundle(bundleRoot);
Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(snapshot, bundleRoot);

auto const manifestPath = Stereo2Spatial::HuggingFaceBundleInstallManifestPath(bundleRoot);
Assert::IsTrue(fs::exists(manifestPath));

auto const manifestText = ReadUtf8File(manifestPath);
Assert::IsTrue(manifestText.find("\"provider\": \"huggingface\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"repo_id\": \"francislabounty/stereo2spatial-v1\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"display_name\": \"stereo2spatial-v1\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"resolved_revision\": \"0123456789abcdef\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"integrity_verified\": false") != std::string::npos);
Assert::IsTrue(manifestText.find("\"file_count\": 4") != std::string::npos);
Assert::IsTrue(manifestText.find("\"sha256\":") != std::string::npos);
Assert::IsTrue(manifestText.find("\"vae/ear_vae_v2.json\"") != std::string::npos);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(HuggingFaceRepositoryDisplayNameUsesRepoLeaf)
{
    Assert::AreEqual(
        L"stereo2spatial-v1",
        Stereo2Spatial::HuggingFaceRepositoryDisplayName(L"francislabounty/stereo2spatial-v1").c_str());
    Assert::AreEqual(
        L"stereo2spatial-v1",
        Stereo2Spatial::HuggingFaceRepositoryDisplayName(L"  francislabounty/stereo2spatial-v1  ").c_str());
    Assert::AreEqual(
        L"stereo2spatial-v1",
        Stereo2Spatial::HuggingFaceRepositoryDisplayName(L"stereo2spatial-v1").c_str());
}

TEST_METHOD(HuggingFaceRepositoryIdNormalizesIdsAndRepositoryUrls)
{
    Assert::AreEqual(
        L"francislabounty/stereo2spatial-v1",
        Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
            L" francislabounty/stereo2spatial-v1 ")
            .c_str());
    Assert::AreEqual(
        L"francislabounty/stereo2spatial-v2",
        Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
            L"https://huggingface.co/francislabounty/stereo2spatial-v2/")
            .c_str());
    Assert::AreEqual(
        L"francislabounty/stereo2spatial-v2",
        Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
            L"HTTPS://WWW.HUGGINGFACE.CO/francislabounty/stereo2spatial-v2")
            .c_str());

    Assert::ExpectException<std::runtime_error>([]()
                                                { (void)Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
                                                      L"https://example.com/owner/model"); });
    Assert::ExpectException<std::runtime_error>([]()
                                                { (void)Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
                                                      L"https://huggingface.co/owner/model/tree/main"); });
    Assert::ExpectException<std::runtime_error>([]()
                                                { (void)Stereo2Spatial::NormalizeHuggingFaceRepositoryId(L"model-only"); });
}

TEST_METHOD(ApprovedHuggingFaceModelCatalogExposesV1AndUnavailableV2)
{
    auto const& catalog = Stereo2Spatial::GetApprovedHuggingFaceModelCatalog();
    Assert::AreEqual(L"stereo2spatial-v1", catalog.recommendedModelId.c_str());
    Assert::AreEqual(2, static_cast<int>(catalog.models.size()));

    auto const* v1 = Stereo2Spatial::FindApprovedHuggingFaceModelCatalogEntry(
        catalog,
        L"STEREO2SPATIAL-V1");
    Assert::IsNotNull(v1);
    Assert::IsTrue(v1->available);
    Assert::AreEqual(L"Stereo2Spatial V1", v1->displayName.c_str());
    Assert::AreEqual(L"legacy_vae", v1->architecture.c_str());
    Assert::AreEqual(L"speaker_layout", v1->outputKind.c_str());
    Assert::AreEqual(L"francislabounty/stereo2spatial-v1", v1->bundlePolicy.repoId.c_str());
    Assert::AreEqual(6, static_cast<int>(v1->bundlePolicy.files.size()));

    auto const* v2 = Stereo2Spatial::FindApprovedHuggingFaceModelCatalogEntry(
        catalog,
        L"stereo2spatial-v2");
    Assert::IsNotNull(v2);
    Assert::IsFalse(v2->available);
    Assert::AreEqual(L"Stereo2Spatial V2", v2->displayName.c_str());
    Assert::AreEqual(L"waveform", v2->architecture.c_str());
    Assert::AreEqual(L"direct_binaural", v2->outputKind.c_str());
    Assert::IsTrue(v2->bundlePolicy.repoId.empty());
    Assert::IsTrue(v2->bundlePolicy.files.empty());

    auto const& selectedV1 = Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
        catalog,
        L"stereo2spatial-v1");
    Assert::IsTrue(v1 == &selectedV1);
    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
                                                      catalog,
                                                      L"stereo2spatial-v2"); });
    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
                                                      catalog,
                                                      L"missing-model"); });

    auto const& compatibilityPolicy = Stereo2Spatial::GetRecommendedHuggingFaceBundlePolicy();
    Assert::AreEqual(v1->bundlePolicy.repoId.c_str(), compatibilityPolicy.repoId.c_str());
    Assert::AreEqual(v1->bundlePolicy.resolvedRevision.c_str(), compatibilityPolicy.resolvedRevision.c_str());
}

TEST_METHOD(ApprovedHuggingFaceModelCatalogSupportsDataOnlyV2Enablement)
{
    TemporaryDirectory temp(L"huggingface_model_catalog");
    auto const catalogPath = temp.Path() / L"catalog.json";
    EnsureFile(
        catalogPath,
        R"json({
  "policy_kind": "approved_huggingface_model_catalog",
  "schema_version": 1,
  "recommended_model_id": "stereo2spatial-v2",
  "models": [
    {
      "id": "stereo2spatial-v2",
      "display_name": "Stereo2Spatial V2",
      "architecture": "waveform",
      "output_kind": "direct_binaural",
      "available": true,
      "repo_id": "https://huggingface.co/francislabounty/stereo2spatial-v2",
      "requested_revision": "0123456789abcdef0123456789abcdef01234567",
      "resolved_revision": "0123456789abcdef0123456789abcdef01234567",
      "files": [
        {
          "relative_path": "model.safetensors",
          "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
          "size_bytes": 1
        }
      ]
    }
  ]
})json");

    auto const catalog = Stereo2Spatial::LoadApprovedHuggingFaceModelCatalog(catalogPath);
    auto const& v2 = Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
        catalog,
        L"stereo2spatial-v2");
    Assert::AreEqual(L"waveform", v2.architecture.c_str());
    Assert::AreEqual(L"direct_binaural", v2.outputKind.c_str());
    Assert::AreEqual(L"francislabounty/stereo2spatial-v2", v2.bundlePolicy.repoId.c_str());
    Assert::AreEqual(1, static_cast<int>(v2.bundlePolicy.files.size()));
}

TEST_METHOD(HuggingFaceRequiredFileIdentitySupportsWaveformAndLegacyBundles)
{
    TemporaryDirectory temp(L"huggingface_required_identity");
    auto const bundleRoot = temp.Path() / L"Bundle";
    auto const manifestPath = Stereo2Spatial::HuggingFaceBundleInstallManifestPath(bundleRoot);
    EnsureFile(
        manifestPath,
        R"json({
  "files": [
    {"relative_path": "config.json", "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},
    {"relative_path": "model.safetensors", "sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"}
  ]
})json");

    auto waveformIdentity = Stereo2Spatial::TryLoadHuggingFaceBundleRequiredFileIdentity(bundleRoot);
    Assert::IsTrue(waveformIdentity.has_value());
    Assert::IsTrue(waveformIdentity->find(L"config.json=") != std::wstring::npos);
    Assert::IsTrue(waveformIdentity->find(L"model.safetensors=") != std::wstring::npos);
    Assert::IsTrue(waveformIdentity->find(L"ear_vae") == std::wstring::npos);

    EnsureFile(
        manifestPath,
        R"json({
  "files": [
    {"relative_path": "config.json", "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},
    {"relative_path": "model.safetensors", "sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"},
    {"relative_path": "vae/ear_vae_v2.json", "sha256": "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"},
    {"relative_path": "vae/ear_vae_v2_48k.pyt", "sha256": "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"}
  ]
})json");

    auto legacyIdentity = Stereo2Spatial::TryLoadHuggingFaceBundleRequiredFileIdentity(bundleRoot);
    Assert::IsTrue(legacyIdentity.has_value());
    Assert::IsTrue(legacyIdentity->find(L"vae/ear_vae_v2.json=") != std::wstring::npos);
    Assert::IsTrue(legacyIdentity->find(L"vae/ear_vae_v2_48k.pyt=") != std::wstring::npos);

    EnsureFile(
        manifestPath,
        R"json({
  "files": [
    {"relative_path": "config.json", "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},
    {"relative_path": "model.safetensors", "sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"},
    {"relative_path": "vae/ear_vae_v2.json", "sha256": "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"}
  ]
})json");
    Assert::IsFalse(
        Stereo2Spatial::TryLoadHuggingFaceBundleRequiredFileIdentity(bundleRoot).has_value());
}

TEST_METHOD(PrepareDownloadedHuggingFaceBundleForInstallEnforcesApprovedDigestPolicy)
{
    TemporaryDirectory temp(L"huggingface_bundle_install_policy");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef";
    snapshot.resolvedRevision = snapshot.revision;

    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);
    Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
        snapshot,
        bundleRoot,
        &approvedPolicy);

    auto const manifestText = ReadUtf8File(
        Stereo2Spatial::HuggingFaceBundleInstallManifestPath(bundleRoot));
    Assert::IsTrue(manifestText.find("\"integrity_verified\": true") != std::string::npos);
    Assert::IsTrue(manifestText.find("\"integrity_mode\": \"approved_sha256_allowlist\"") != std::string::npos);

    auto invalidPolicy = approvedPolicy;
    Assert::IsFalse(invalidPolicy.files.empty());
    invalidPolicy.files.front().sha256.assign(64, L'0');

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
                                                      snapshot,
                                                      bundleRoot,
                                                      &invalidPolicy); });
}

TEST_METHOD(PrepareDownloadedHuggingFaceBundleForInstallRejectsMissingAndUnsafePaths)
{
    TemporaryDirectory temp(L"huggingface_bundle_install_invalid");

    auto const missingBundleRoot = temp.Path() / L"MissingBundle";
    EnsureValidModelBundle(missingBundleRoot);
    auto const snapshot = MakeSnapshotForBundle(missingBundleRoot);
    fs::remove(missingBundleRoot / L"vae" / L"ear_vae_v2.json");

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(snapshot, missingBundleRoot); });

    auto const traversalBundleRoot = temp.Path() / L"TraversalBundle";
    EnsureValidModelBundle(traversalBundleRoot);
    auto traversalSnapshot = MakeSnapshotForBundle(traversalBundleRoot);
    traversalSnapshot.files = {
        {L"config.json", static_cast<uint64_t>(fs::file_size(traversalBundleRoot / L"config.json"))},
        {L"..\\outside.json", 1},
    };

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(traversalSnapshot, traversalBundleRoot); });
}

TEST_METHOD(PrepareDownloadedHuggingFaceBundleForInstallRejectsDuplicateAndCollidingFileEntries)
{
    TemporaryDirectory temp(L"huggingface_bundle_install_duplicates");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto duplicateSnapshot = MakeSnapshotForBundle(bundleRoot);
    duplicateSnapshot.files = {
        {L"config.json", static_cast<uint64_t>(fs::file_size(bundleRoot / L"config.json"))},
        {L".\\config.json", static_cast<uint64_t>(fs::file_size(bundleRoot / L"config.json"))},
        {L"model.safetensors", static_cast<uint64_t>(fs::file_size(bundleRoot / L"model.safetensors"))},
        {L"vae/ear_vae_v2.json", static_cast<uint64_t>(fs::file_size(bundleRoot / L"vae" / L"ear_vae_v2.json"))},
    };

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(duplicateSnapshot, bundleRoot); });

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef0123456789abcdef01234567";
    snapshot.resolvedRevision = snapshot.revision;
    auto approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);
    approvedPolicy.files.push_back({
        L"Config.json",
        approvedPolicy.files.front().sha256,
        approvedPolicy.files.front().sizeBytes,
    });

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
                                                      snapshot,
                                                      bundleRoot,
                                                      &approvedPolicy); });
}

TEST_METHOD(RecommendedHuggingFaceBundlePolicyPinsImmutableRevisionAndDigests)
{
    auto const& policy = Stereo2Spatial::GetRecommendedHuggingFaceBundlePolicy();
    Assert::AreEqual(L"francislabounty/stereo2spatial-v1", policy.repoId.c_str());
    Assert::IsFalse(policy.requestedRevision.empty());
    Assert::AreEqual(policy.requestedRevision.c_str(), policy.resolvedRevision.c_str());
    Assert::IsTrue(policy.requestedRevision.find(L"main") == std::wstring::npos);
    Assert::AreEqual(6, static_cast<int>(policy.files.size()));

    std::unordered_map<std::wstring, std::wstring> expectedDigestsByPath{
        {L".gitattributes", L"3b6300daf8b8718a49de01999b869da4f38d6bbc7cc7202c1ef2a65a79398d7b"},
        {L"README.md", L"5f8096a385603eef12ace3c82656d4c0b77bf0b5cf31b27f7bfcaec78ccc87bb"},
        {L"config.json", L"47acf06d7e8be6d7f771693cd861c8fca21fa33b01b31a3c3332fb1566a7ea32"},
        {L"model.safetensors", L"2bed64c792059092186c07fc82c3753e22e7f17624cb013a7a80d2b15c9b6ad2"},
        {L"vae/ear_vae_v2.json", L"7797e3d5e7560487690987a0a52e3b2c715ba44dad6caca61ff8d920b93b8ba8"},
        {L"vae/ear_vae_v2_48k.pyt", L"cc53f3f043aaae01307ffe1439b3a1c9d9e019652e6c13e089cd18d6037c2d3f"},
    };

    for (auto const& file : policy.files)
    {
        Assert::IsFalse(file.relativePath.empty());
        Assert::AreEqual(static_cast<size_t>(64), file.sha256.size());
        Assert::IsTrue(file.sizeBytes > 0);

        auto const expectedDigest = expectedDigestsByPath.find(file.relativePath);
        Assert::IsTrue(
            expectedDigest != expectedDigestsByPath.end(),
            L"Recommended policy contained an unexpected file path.");
        Assert::AreEqual(
            expectedDigest->second.c_str(),
            file.sha256.c_str(),
            L"Recommended policy digests must match the approved SHA-256 allowlist for the pinned revision.");
    }
}

TEST_METHOD(BuildApprovedHuggingFaceDownloadSnapshotRestrictsFilesToApprovedManifest)
{
    TemporaryDirectory temp(L"huggingface_download_snapshot");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef0123456789abcdef01234567";
    snapshot.resolvedRevision = snapshot.revision;

    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);
    auto constrainedSnapshot =
        Stereo2Spatial::BuildApprovedHuggingFaceDownloadSnapshot(snapshot, approvedPolicy);

    Assert::AreEqual(approvedPolicy.repoId.c_str(), constrainedSnapshot.repoId.c_str());
    Assert::AreEqual(approvedPolicy.requestedRevision.c_str(), constrainedSnapshot.revision.c_str());
    Assert::AreEqual(approvedPolicy.resolvedRevision.c_str(), constrainedSnapshot.resolvedRevision.c_str());
    Assert::AreEqual(
        static_cast<size_t>(approvedPolicy.files.size()),
        constrainedSnapshot.files.size());
    for (size_t index = 0; index < approvedPolicy.files.size(); ++index)
    {
        Assert::AreEqual(
            approvedPolicy.files[index].relativePath.c_str(),
            constrainedSnapshot.files[index].relativePath.c_str());
        Assert::AreEqual(
            approvedPolicy.files[index].sizeBytes,
            constrainedSnapshot.files[index].sizeBytes);
    }
}

TEST_METHOD(BuildApprovedHuggingFaceDownloadSnapshotRejectsUnexpectedOrMissingFiles)
{
    TemporaryDirectory temp(L"huggingface_download_snapshot_invalid");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef0123456789abcdef01234567";
    snapshot.resolvedRevision = snapshot.revision;
    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);

    auto unexpectedSnapshot = snapshot;
    unexpectedSnapshot.files.push_back({L"notes.txt", 1});
    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::BuildApprovedHuggingFaceDownloadSnapshot(
                                                      unexpectedSnapshot,
                                                      approvedPolicy); });

    auto missingSnapshot = snapshot;
    missingSnapshot.files.pop_back();
    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::BuildApprovedHuggingFaceDownloadSnapshot(
                                                      missingSnapshot,
                                                      approvedPolicy); });
}

TEST_METHOD(BuildApprovedHuggingFaceDownloadSnapshotRejectsFileSizeMismatch)
{
    TemporaryDirectory temp(L"huggingface_download_snapshot_size_mismatch");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef0123456789abcdef01234567";
    snapshot.resolvedRevision = snapshot.revision;
    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);

    Assert::IsFalse(snapshot.files.empty());
    ++snapshot.files.front().sizeBytes;

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::BuildApprovedHuggingFaceDownloadSnapshot(
                                                      snapshot,
                                                      approvedPolicy); });
}

TEST_METHOD(ThrowIfApprovedHuggingFaceBundleInstallInvalidRejectsDriftedManagedBundle)
{
    TemporaryDirectory temp(L"huggingface_bundle_verify");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    snapshot.revision = L"0123456789abcdef0123456789abcdef01234567";
    snapshot.resolvedRevision = snapshot.revision;
    auto const approvedPolicy = BuildApprovedPolicyForBundle(snapshot, bundleRoot);
    Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(
        snapshot,
        bundleRoot,
        &approvedPolicy);

    Stereo2Spatial::ThrowIfApprovedHuggingFaceBundleInstallInvalid(
        bundleRoot,
        approvedPolicy);

    auto const weightsPath = bundleRoot / L"model.safetensors";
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

    Assert::ExpectException<std::runtime_error>([&]()
                                                { Stereo2Spatial::ThrowIfApprovedHuggingFaceBundleInstallInvalid(
                                                      bundleRoot,
                                                      approvedPolicy); });
}

TEST_METHOD(ResolveModelBundleIdentityForQueueingUsesStableManagedInstallIdentity)
{
    TemporaryDirectory temp(L"huggingface_queue_identity");
    auto const bundleRoot = temp.Path() / L"Bundle";
    EnsureValidModelBundle(bundleRoot);

    auto snapshot = MakeSnapshotForBundle(bundleRoot);
    Stereo2Spatial::PrepareDownloadedHuggingFaceBundleForInstall(snapshot, bundleRoot);

    auto const identityBeforeDrift =
        Stereo2Spatial::ResolveModelBundleIdentityForQueueing(bundleRoot);
    Assert::AreEqual(
        std::wstring(Stereo2Spatial::kManagedVerifiedInstallModelIdentityKind).c_str(),
        identityBeforeDrift.provenanceKind.c_str());
    Assert::IsTrue(
        identityBeforeDrift.provenanceValue.find(L"\"model_class\":\"managed_verified\"") != std::wstring::npos);
    Assert::IsTrue(
        identityBeforeDrift.provenanceValue.find(L"\"provider\":\"huggingface\"") != std::wstring::npos);
    Assert::IsTrue(
        identityBeforeDrift.provenanceValue.find(L"\"repo_id\":\"francislabounty/stereo2spatial-v1\"") != std::wstring::npos);

    auto const weightsPath = bundleRoot / L"model.safetensors";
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

    auto const identityAfterDrift =
        Stereo2Spatial::ResolveModelBundleIdentityForQueueing(bundleRoot);
    auto const runtimeIdentityAfterDrift =
        Stereo2Spatial::CaptureModelBundleIdentity(bundleRoot);

    Assert::AreEqual(
        identityBeforeDrift.provenanceValue.c_str(),
        runtimeIdentityAfterDrift.provenanceValue.c_str(),
        L"Managed bundle identity should reflect the recorded install contract, not per-run hashing.");
    Assert::AreEqual(
        identityBeforeDrift.provenanceValue.c_str(),
        identityAfterDrift.provenanceValue.c_str(),
        L"Managed install identity should remain stable after install-time verification.");
}
}
;
}
