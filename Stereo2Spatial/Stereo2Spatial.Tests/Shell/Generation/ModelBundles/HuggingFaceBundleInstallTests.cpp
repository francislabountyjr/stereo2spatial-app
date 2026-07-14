#include "TestSupport.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.Internal.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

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
#include <unordered_map>
#include <type_traits>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#pragma comment(lib, "bcrypt.lib")

namespace
{
namespace fs = std::filesystem;

fs::path CurrentTestModuleDirectory()
{
    HMODULE moduleHandle = nullptr;
    if (!::GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&CurrentTestModuleDirectory),
            &moduleHandle) ||
        moduleHandle == nullptr)
    {
        throw std::runtime_error("Failed to resolve the test module path.");
    }

    std::wstring modulePath(32768, L'\0');
    auto const length = ::GetModuleFileNameW(
        moduleHandle,
        modulePath.data(),
        static_cast<DWORD>(modulePath.size()));
    if (length == 0 || length >= modulePath.size())
    {
        throw std::runtime_error("Failed to read the test module path.");
    }

    modulePath.resize(length);
    return fs::path(modulePath).parent_path();
}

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
                                                                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ApprovedHuggingFaceModelCatalogExposesAvailableV1AndV2)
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

TEST_METHOD(ApprovedHuggingFaceModelCatalogExposesAvailableV1AndV2)
{
    auto const& catalog = Stereo2Spatial::GetApprovedHuggingFaceModelCatalog();
    Assert::AreEqual(L"stereo2spatial-v2", catalog.recommendedModelId.c_str());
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
    Assert::IsTrue(v2->available);
    Assert::AreEqual(L"Stereo2Spatial V2", v2->displayName.c_str());
    Assert::AreEqual(L"waveform", v2->architecture.c_str());
    Assert::AreEqual(L"direct_binaural", v2->outputKind.c_str());
    Assert::AreEqual(
        L"francislabounty/stereo2spatial-v2-binaural",
        v2->bundlePolicy.repoId.c_str());
    Assert::AreEqual(
        L"3abccfcac141c1effd3e260e43cd8814ae864efc",
        v2->bundlePolicy.requestedRevision.c_str());
    Assert::AreEqual(
        v2->bundlePolicy.requestedRevision.c_str(),
        v2->bundlePolicy.resolvedRevision.c_str());
    Assert::AreEqual(5, static_cast<int>(v2->bundlePolicy.files.size()));

    struct ExpectedFile
    {
        std::wstring sha256;
        uint64_t sizeBytes;
    };
    std::unordered_map<std::wstring, ExpectedFile> const expectedV2Files{
        {L".gitattributes", {L"11ad7efa24975ee4b0c3c3a38ed18737f0658a5f75a0a96787b576a78a023361", 1519}},
        {L"LICENSE", {L"6840be776f09c31125bef61d9b6263f7627a2514f7d76aabdd61d98de0b2ccdf", 11346}},
        {L"README.md", {L"3d094d58ca5d89018d1d69cc0b075b32c2110c2d76515d75b3e941f3982b244a", 5289}},
        {L"config.json", {L"0425d2b7cc406d96594f798e3bef6b6ff9a452072ce9da852491d33b40c47b72", 1892}},
        {L"model.safetensors", {L"e99c0720aeb0bad33d94fc0ab86412c8d488a7dfcfd9159a0b94bf1272583dcc", 1138461512}},
    };
    for (auto const& file : v2->bundlePolicy.files)
    {
        auto const expected = expectedV2Files.find(file.relativePath);
        Assert::IsTrue(
            expected != expectedV2Files.end(),
            L"V2 policy contained an unexpected file path.");
        Assert::AreEqual(expected->second.sha256.c_str(), file.sha256.c_str());
        Assert::IsTrue(expected->second.sizeBytes == file.sizeBytes);
    }

    auto const& selectedV1 = Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
        catalog,
        L"stereo2spatial-v1");
    Assert::IsTrue(v1 == &selectedV1);
    auto const& selectedV2 = Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
        catalog,
        L"stereo2spatial-v2");
    Assert::IsTrue(v2 == &selectedV2);
    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)Stereo2Spatial::SelectAvailableHuggingFaceModelCatalogEntry(
                                                      catalog,
                                                      L"missing-model"); });

    auto const& compatibilityPolicy = Stereo2Spatial::GetRecommendedHuggingFaceBundlePolicy();
    Assert::AreEqual(v2->bundlePolicy.repoId.c_str(), compatibilityPolicy.repoId.c_str());
    Assert::AreEqual(v2->bundlePolicy.resolvedRevision.c_str(), compatibilityPolicy.resolvedRevision.c_str());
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
    Assert::AreEqual(L"francislabounty/stereo2spatial-v2-binaural", policy.repoId.c_str());
    Assert::IsFalse(policy.requestedRevision.empty());
    Assert::AreEqual(policy.requestedRevision.c_str(), policy.resolvedRevision.c_str());
    Assert::IsTrue(policy.requestedRevision.find(L"main") == std::wstring::npos);
    Assert::AreEqual(5, static_cast<int>(policy.files.size()));

    std::unordered_map<std::wstring, std::wstring> expectedDigestsByPath{
        {L".gitattributes", L"11ad7efa24975ee4b0c3c3a38ed18737f0658a5f75a0a96787b576a78a023361"},
        {L"LICENSE", L"6840be776f09c31125bef61d9b6263f7627a2514f7d76aabdd61d98de0b2ccdf"},
        {L"README.md", L"3d094d58ca5d89018d1d69cc0b075b32c2110c2d76515d75b3e941f3982b244a"},
        {L"config.json", L"0425d2b7cc406d96594f798e3bef6b6ff9a452072ce9da852491d33b40c47b72"},
        {L"model.safetensors", L"e99c0720aeb0bad33d94fc0ab86412c8d488a7dfcfd9159a0b94bf1272583dcc"},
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

    auto const compatibilityPolicy =
        Stereo2Spatial::Detail::HuggingFaceBundleInstall::LoadApprovedBundlePolicyFromFile(
            CurrentTestModuleDirectory() /
            L"ReleasePolicy" /
            L"RecommendedHuggingFaceBundlePolicy.json");
    Assert::AreEqual(policy.repoId.c_str(), compatibilityPolicy.repoId.c_str());
    Assert::AreEqual(policy.requestedRevision.c_str(), compatibilityPolicy.requestedRevision.c_str());
    Assert::AreEqual(policy.resolvedRevision.c_str(), compatibilityPolicy.resolvedRevision.c_str());
    Assert::IsTrue(policy.files.size() == compatibilityPolicy.files.size());
    for (size_t index = 0; index < policy.files.size(); ++index)
    {
        Assert::AreEqual(
            policy.files[index].relativePath.c_str(),
            compatibilityPolicy.files[index].relativePath.c_str());
        Assert::AreEqual(
            policy.files[index].sha256.c_str(),
            compatibilityPolicy.files[index].sha256.c_str());
        Assert::IsTrue(policy.files[index].sizeBytes == compatibilityPolicy.files[index].sizeBytes);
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
