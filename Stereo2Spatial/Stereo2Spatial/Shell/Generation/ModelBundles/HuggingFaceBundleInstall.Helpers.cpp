#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.Internal.h"

#include <Windows.h>
#include <bcrypt.h>
#include <winrt/base.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace
{
namespace fs = std::filesystem;

constexpr std::wstring_view kRecommendedPolicyRelativePath =
    L"ReleasePolicy\\RecommendedHuggingFaceBundlePolicy.json";
constexpr std::wstring_view kModelCatalogRelativePath =
    L"ReleasePolicy\\ApprovedHuggingFaceModelCatalog.json";

std::string NtStatusHexString(NTSTATUS status)
{
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setw(8) << std::setfill('0')
           << static_cast<uint32_t>(status);
    return stream.str();
}

void CheckNtStatus(NTSTATUS status, char const* action)
{
    if (BCRYPT_SUCCESS(status))
    {
        return;
    }

    throw std::runtime_error(std::string(action) + " failed with NTSTATUS " + NtStatusHexString(status) + ".");
}

fs::path CurrentModuleDirectory()
{
    HMODULE moduleHandle = nullptr;
    if (!::GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&Stereo2Spatial::GetRecommendedHuggingFaceBundlePolicy),
            &moduleHandle) ||
        moduleHandle == nullptr)
    {
        throw std::runtime_error("Failed to resolve the current module for model policy lookup.");
    }

    std::wstring pathBuffer(MAX_PATH, L'\0');
    while (true)
    {
        auto const written = ::GetModuleFileNameW(
            moduleHandle,
            pathBuffer.data(),
            static_cast<DWORD>(pathBuffer.size()));
        if (written == 0)
        {
            throw std::runtime_error("Failed to resolve the current module path for model policy lookup.");
        }

        if (written < pathBuffer.size() - 1)
        {
            pathBuffer.resize(written);
            return fs::path(pathBuffer).parent_path();
        }

        pathBuffer.resize(pathBuffer.size() * 2);
    }
}

std::wstring BytesToLowerHex(std::vector<uint8_t> const& bytes)
{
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
    hex.resize(bytes.size() * 2);

    size_t writeIndex = 0;
    for (auto const byte : bytes)
    {
        hex[writeIndex++] = kHexDigits[(byte >> 4) & 0x0F];
        hex[writeIndex++] = kHexDigits[byte & 0x0F];
    }

    return hex;
}
} // namespace

namespace Stereo2Spatial::Detail::HuggingFaceBundleInstall
{
std::string WideToUtf8(std::wstring_view value)
{
    if (value.empty())
    {
        return {};
    }

    auto const requiredSize = ::WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        nullptr,
        0,
        nullptr,
        nullptr);
    if (requiredSize <= 0)
    {
        throw std::runtime_error("Failed to convert a wide string to UTF-8.");
    }

    std::string converted(static_cast<size_t>(requiredSize), '\0');
    auto const written = ::WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        converted.data(),
        requiredSize,
        nullptr,
        nullptr);
    if (written <= 0)
    {
        throw std::runtime_error("Failed to convert a wide string to UTF-8.");
    }

    converted.resize(static_cast<size_t>(written));
    return converted;
}

std::wstring JsonStringValue(nlohmann::json const& document, char const* key)
{
    auto const entry = document.find(key);
    if (entry == document.end() || !entry->is_string())
    {
        return {};
    }

    auto const value = winrt::to_hstring(entry->get<std::string>());
    return std::wstring(value.c_str(), value.size());
}

std::optional<nlohmann::json> TryLoadInstallManifestDocument(fs::path const& bundleRoot)
{
    auto const manifestPath = Stereo2Spatial::HuggingFaceBundleInstallManifestPath(bundleRoot);
    std::ifstream stream(manifestPath, std::ios::binary);
    if (!stream)
    {
        return std::nullopt;
    }

    auto const document = nlohmann::json::parse(stream, nullptr, true, true);
    if (!document.is_object())
    {
        throw std::runtime_error("Managed model install manifest root must be a JSON object.");
    }

    return document;
}

std::wstring CurrentUtcTimestamp()
{
    SYSTEMTIME utc{};
    ::GetSystemTime(&utc);

    std::wostringstream stream;
    stream << std::setfill(L'0')
           << std::setw(4) << utc.wYear << L"-"
           << std::setw(2) << utc.wMonth << L"-"
           << std::setw(2) << utc.wDay << L"T"
           << std::setw(2) << utc.wHour << L":"
           << std::setw(2) << utc.wMinute << L":"
           << std::setw(2) << utc.wSecond << L"Z";
    return stream.str();
}

std::string RepositoryTypeText(Stereo2Spatial::HuggingFaceRepositoryType repositoryType)
{
    return repositoryType == Stereo2Spatial::HuggingFaceRepositoryType::Dataset
               ? "dataset"
               : "model";
}

std::wstring NormalizeSha256(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(value.size());
    for (wchar_t character : value)
    {
        if (character == L' ' || character == L'\t' || character == L'\r' || character == L'\n')
        {
            continue;
        }

        auto const lowered = static_cast<wchar_t>(std::towlower(character));
        if (!((lowered >= L'0' && lowered <= L'9') || (lowered >= L'a' && lowered <= L'f')))
        {
            throw std::runtime_error("Approved Hugging Face bundle policy contained an invalid SHA-256 digest.");
        }

        normalized.push_back(lowered);
    }

    if (normalized.size() != 64)
    {
        throw std::runtime_error("Approved Hugging Face bundle policy contained an invalid SHA-256 digest.");
    }

    return normalized;
}

std::wstring NormalizeImmutableRevision(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(value.size());
    for (wchar_t character : value)
    {
        if (character == L' ' || character == L'\t' || character == L'\r' || character == L'\n')
        {
            continue;
        }

        auto const lowered = static_cast<wchar_t>(std::towlower(character));
        if (!((lowered >= L'0' && lowered <= L'9') || (lowered >= L'a' && lowered <= L'f')))
        {
            throw std::runtime_error("Recommended Hugging Face bundle policy contained an invalid immutable revision.");
        }

        normalized.push_back(lowered);
    }

    if (normalized.size() != 40)
    {
        throw std::runtime_error("Recommended Hugging Face bundle policy contained an invalid immutable revision.");
    }

    return normalized;
}

fs::path RecommendedPolicyPath()
{
    return CurrentModuleDirectory() / fs::path(kRecommendedPolicyRelativePath);
}

fs::path ModelCatalogPath()
{
    return CurrentModuleDirectory() / fs::path(kModelCatalogRelativePath);
}

std::wstring ComputeFileSha256(fs::path const& path)
{
    BCRYPT_ALG_HANDLE rawAlgorithm = nullptr;
    CheckNtStatus(
        ::BCryptOpenAlgorithmProvider(&rawAlgorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0),
        "Opening SHA-256 provider");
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
    CheckNtStatus(
        ::BCryptGetProperty(
            algorithm.get(),
            BCRYPT_OBJECT_LENGTH,
            reinterpret_cast<PUCHAR>(&hashObjectSize),
            sizeof(hashObjectSize),
            &bytesWritten,
            0),
        "Querying SHA-256 hash object size");

    DWORD hashSize = 0;
    CheckNtStatus(
        ::BCryptGetProperty(
            algorithm.get(),
            BCRYPT_HASH_LENGTH,
            reinterpret_cast<PUCHAR>(&hashSize),
            sizeof(hashSize),
            &bytesWritten,
            0),
        "Querying SHA-256 hash size");

    std::vector<uint8_t> hashObject(hashObjectSize);
    BCRYPT_HASH_HANDLE rawHash = nullptr;
    CheckNtStatus(
        ::BCryptCreateHash(
            algorithm.get(),
            &rawHash,
            hashObject.data(),
            hashObjectSize,
            nullptr,
            0,
            0),
        "Creating SHA-256 hash");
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
    if (!stream)
    {
        throw std::runtime_error("Failed to open bundle file for integrity verification: " + path.string());
    }

    std::vector<char> buffer(64 * 1024);
    while (stream)
    {
        stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto const chunkSize = stream.gcount();
        if (chunkSize <= 0)
        {
            break;
        }

        CheckNtStatus(
            ::BCryptHashData(
                hash.get(),
                reinterpret_cast<PUCHAR>(buffer.data()),
                static_cast<ULONG>(chunkSize),
                0),
            "Hashing bundle file data");
    }

    if (!stream.eof())
    {
        throw std::runtime_error("Failed while reading bundle file for integrity verification: " + path.string());
    }

    std::vector<uint8_t> digest(hashSize);
    CheckNtStatus(
        ::BCryptFinishHash(hash.get(), digest.data(), hashSize, 0),
        "Finalizing SHA-256 hash");
    return BytesToLowerHex(digest);
}

uint64_t CheckedAddByteCount(
    uint64_t currentTotal,
    uint64_t increment,
    char const* overflowMessage)
{
    if (increment > std::numeric_limits<uint64_t>::max() - currentTotal)
    {
        throw std::runtime_error(overflowMessage);
    }

    return currentTotal + increment;
}

std::unordered_map<std::wstring, ApprovedBundleExpectation> BuildApprovedBundleExpectationMap(
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy)
{
    std::unordered_map<std::wstring, ApprovedBundleExpectation> expectations;
    expectations.reserve(policy.files.size());
    for (auto const& file : policy.files)
    {
        auto const normalizedRelativePath =
            Stereo2Spatial::NormalizeHuggingFaceRelativePath(file.relativePath).generic_wstring();
        auto const relativePathKey =
            Stereo2Spatial::NormalizeHuggingFaceRelativePathKey(normalizedRelativePath);
        if (!expectations.emplace(
                             relativePathKey,
                             ApprovedBundleExpectation{
                                 normalizedRelativePath,
                                 NormalizeSha256(file.sha256),
                                 file.sizeBytes,
                             })
                 .second)
        {
            throw std::runtime_error(
                "Approved Hugging Face bundle policy contained duplicate or colliding file entries.");
        }
    }

    return expectations;
}

void ThrowIfUnexpectedManagedBundleFilesPresent(
    fs::path const& bundleRoot,
    std::unordered_map<std::wstring, ApprovedBundleExpectation> const& approvedExpectations)
{
    std::error_code error;
    auto const manifestPath = Stereo2Spatial::HuggingFaceBundleInstallManifestPath(bundleRoot);
    auto iterator = fs::recursive_directory_iterator(
        bundleRoot,
        fs::directory_options::skip_permission_denied,
        error);
    if (error)
    {
        throw std::runtime_error(
            "Failed to inspect the managed model bundle for approved-file verification.");
    }

    for (auto const end = fs::recursive_directory_iterator(); iterator != end; iterator.increment(error))
    {
        if (error)
        {
            throw std::runtime_error(
                "Failed while walking the managed model bundle for approved-file verification.");
        }

        auto const candidatePath = iterator->path();
        auto const status = iterator->symlink_status(error);
        if (error)
        {
            throw std::runtime_error(
                "Failed to inspect a managed model bundle file during approved-file verification.");
        }
        if (fs::is_symlink(status))
        {
            throw std::runtime_error(
                "Managed model bundle contained a symbolic link, which is not allowed.");
        }
        if (!fs::is_regular_file(status))
        {
            continue;
        }
        if (candidatePath.lexically_normal() == manifestPath.lexically_normal())
        {
            continue;
        }

        auto const relativePath = candidatePath.lexically_relative(bundleRoot);
        auto const normalizedRelativePath =
            Stereo2Spatial::NormalizeHuggingFaceRelativePath(relativePath.generic_wstring()).generic_wstring();
        auto const relativePathKey =
            Stereo2Spatial::NormalizeHuggingFaceRelativePathKey(normalizedRelativePath);
        if (approvedExpectations.find(relativePathKey) == approvedExpectations.end())
        {
            throw std::runtime_error(
                "Managed model bundle contained an unexpected file outside the approved manifest: " +
                WideToUtf8(normalizedRelativePath));
        }
    }
}

namespace
{
std::wstring TrimmedCatalogString(std::wstring_view value)
{
    auto const first = value.find_first_not_of(L" \t\r\n");
    if (first == std::wstring_view::npos)
    {
        return {};
    }

    auto const last = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(first, last - first + 1));
}

std::wstring LowercaseCatalogString(std::wstring_view value)
{
    std::wstring normalized(value);
    for (auto& character : normalized)
    {
        character = static_cast<wchar_t>(std::towlower(character));
    }
    return normalized;
}

std::wstring NormalizeCatalogModelId(std::wstring_view value)
{
    auto normalized = LowercaseCatalogString(TrimmedCatalogString(value));
    if (normalized.empty())
    {
        throw std::runtime_error("Approved Hugging Face model catalog contained an empty model ID.");
    }
    for (auto const character : normalized)
    {
        if (!((character >= L'a' && character <= L'z') ||
              (character >= L'0' && character <= L'9') ||
              character == L'-' ||
              character == L'_' ||
              character == L'.'))
        {
            throw std::runtime_error("Approved Hugging Face model catalog contained an invalid model ID.");
        }
    }
    return normalized;
}

nlohmann::json ReadPolicyObject(fs::path const& path, char const* label)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error(std::string("Failed to open the ") + label + " file: " + path.string());
    }

    auto const document = nlohmann::json::parse(stream, nullptr, true, true);
    if (!document.is_object())
    {
        throw std::runtime_error(std::string(label) + " file was not a JSON object.");
    }
    return document;
}

Stereo2Spatial::ApprovedHuggingFaceBundlePolicy ParseApprovedBundlePolicyFields(
    nlohmann::json const& document)
{
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
    policy.repoId = Stereo2Spatial::NormalizeHuggingFaceRepositoryId(
        JsonStringValue(document, "repo_id"));
    policy.requestedRevision = NormalizeImmutableRevision(
        JsonStringValue(document, "requested_revision"));
    policy.resolvedRevision = NormalizeImmutableRevision(
        JsonStringValue(document, "resolved_revision"));
    if (policy.requestedRevision != policy.resolvedRevision)
    {
        throw std::runtime_error(
            "Recommended model policy must pin the requested revision to the immutable resolved revision.");
    }

    auto const filesIt = document.find("files");
    if (filesIt == document.end() || !filesIt->is_array() || filesIt->empty())
    {
        throw std::runtime_error("Recommended model policy did not define any approved files.");
    }

    policy.files.reserve(filesIt->size());
    for (auto const& file : *filesIt)
    {
        if (!file.is_object())
        {
            throw std::runtime_error("Recommended model policy contained an invalid file entry.");
        }

        auto const relativePath = JsonStringValue(file, "relative_path");
        auto const normalizedRelativePath =
            Stereo2Spatial::NormalizeHuggingFaceRelativePath(relativePath).generic_wstring();
        auto const sha256 = NormalizeSha256(JsonStringValue(file, "sha256"));
        auto const sizeIt = file.find("size_bytes");
        if (sizeIt == file.end() ||
            (!sizeIt->is_number_unsigned() && !sizeIt->is_number_integer()))
        {
            throw std::runtime_error("Recommended model policy contained an invalid file size.");
        }
        uint64_t sizeBytes = 0;
        if (sizeIt->is_number_unsigned())
        {
            sizeBytes = sizeIt->get<uint64_t>();
        }
        else
        {
            auto const signedSize = sizeIt->get<int64_t>();
            if (signedSize > 0)
            {
                sizeBytes = static_cast<uint64_t>(signedSize);
            }
        }
        if (sizeBytes == 0)
        {
            throw std::runtime_error("Recommended model policy contained a zero-length file entry.");
        }

        policy.files.push_back({
            normalizedRelativePath,
            sha256,
            sizeBytes,
        });
    }

    [[maybe_unused]] auto const expectations = BuildApprovedBundleExpectationMap(policy);
    return policy;
}
} // namespace

Stereo2Spatial::ApprovedHuggingFaceBundlePolicy LoadApprovedBundlePolicyFromFile(fs::path const& policyPath)
{
    auto const document = ReadPolicyObject(policyPath, "recommended model policy");

    auto const policyKind = document.value("policy_kind", std::string{});
    if (policyKind != "approved_huggingface_bundle")
    {
        throw std::runtime_error("Recommended model policy file used an unsupported policy kind.");
    }

    auto const schemaVersion = document.value("schema_version", 0);
    if (schemaVersion != 1)
    {
        throw std::runtime_error("Recommended model policy file used an unsupported schema version.");
    }

    return ParseApprovedBundlePolicyFields(document);
}

Stereo2Spatial::ApprovedHuggingFaceModelCatalog LoadApprovedModelCatalogFromFile(fs::path const& catalogPath)
{
    auto const document = ReadPolicyObject(catalogPath, "approved model catalog");
    if (document.value("policy_kind", std::string{}) != "approved_huggingface_model_catalog")
    {
        throw std::runtime_error("Approved model catalog used an unsupported policy kind.");
    }
    if (document.value("schema_version", 0) != 1)
    {
        throw std::runtime_error("Approved model catalog used an unsupported schema version.");
    }

    Stereo2Spatial::ApprovedHuggingFaceModelCatalog catalog;
    catalog.recommendedModelId = NormalizeCatalogModelId(
        JsonStringValue(document, "recommended_model_id"));

    auto const modelsIt = document.find("models");
    if (modelsIt == document.end() || !modelsIt->is_array() || modelsIt->empty())
    {
        throw std::runtime_error("Approved model catalog did not define any models.");
    }

    std::unordered_set<std::wstring> modelIds;
    catalog.models.reserve(modelsIt->size());
    for (auto const& modelDocument : *modelsIt)
    {
        if (!modelDocument.is_object())
        {
            throw std::runtime_error("Approved model catalog contained an invalid model entry.");
        }

        Stereo2Spatial::ApprovedHuggingFaceModelCatalogEntry model;
        model.modelId = NormalizeCatalogModelId(JsonStringValue(modelDocument, "id"));
        if (!modelIds.insert(model.modelId).second)
        {
            throw std::runtime_error("Approved model catalog contained duplicate model IDs.");
        }

        model.displayName = TrimmedCatalogString(JsonStringValue(modelDocument, "display_name"));
        model.architecture = LowercaseCatalogString(
            TrimmedCatalogString(JsonStringValue(modelDocument, "architecture")));
        model.outputKind = LowercaseCatalogString(
            TrimmedCatalogString(JsonStringValue(modelDocument, "output_kind")));
        if (model.displayName.empty())
        {
            throw std::runtime_error("Approved model catalog entry did not define a display name.");
        }
        if (model.architecture != L"legacy_vae" && model.architecture != L"waveform")
        {
            throw std::runtime_error("Approved model catalog entry used an unsupported architecture.");
        }
        if (model.outputKind != L"direct_binaural" && model.outputKind != L"speaker_layout")
        {
            throw std::runtime_error("Approved model catalog entry used an unsupported output kind.");
        }

        auto const availableIt = modelDocument.find("available");
        if (availableIt == modelDocument.end() || !availableIt->is_boolean())
        {
            throw std::runtime_error("Approved model catalog entry did not define a boolean availability state.");
        }
        model.available = availableIt->get<bool>();

        auto const repoId = TrimmedCatalogString(JsonStringValue(modelDocument, "repo_id"));
        auto const requestedRevision = TrimmedCatalogString(
            JsonStringValue(modelDocument, "requested_revision"));
        auto const resolvedRevision = TrimmedCatalogString(
            JsonStringValue(modelDocument, "resolved_revision"));
        auto const filesIt = modelDocument.find("files");
        if (filesIt == modelDocument.end() || !filesIt->is_array())
        {
            throw std::runtime_error("Approved model catalog entry did not define a file manifest.");
        }

        bool const hasPolicyData = !repoId.empty() ||
                                   !requestedRevision.empty() ||
                                   !resolvedRevision.empty() ||
                                   !filesIt->empty();
        if (model.available || hasPolicyData)
        {
            model.bundlePolicy = ParseApprovedBundlePolicyFields(modelDocument);
        }

        catalog.models.push_back(std::move(model));
    }

    auto const recommended = std::find_if(
        catalog.models.begin(),
        catalog.models.end(),
        [&](Stereo2Spatial::ApprovedHuggingFaceModelCatalogEntry const& model)
        {
            return model.modelId == catalog.recommendedModelId;
        });
    if (recommended == catalog.models.end())
    {
        throw std::runtime_error("Approved model catalog recommended an unknown model ID.");
    }
    if (!recommended->available)
    {
        throw std::runtime_error("Approved model catalog recommended a model that is not available.");
    }

    return catalog;
}

void WriteManifestAtomically(
    fs::path const& manifestPath,
    nlohmann::json const& manifest)
{
    auto tempPath = manifestPath;
    tempPath += L".tmp";

    std::error_code error;
    fs::remove(tempPath, error);
    error.clear();

    {
        std::ofstream stream(tempPath, std::ios::binary | std::ios::trunc);
        if (!stream)
        {
            throw std::runtime_error("Failed to create the bundle install manifest.");
        }

        auto const text = manifest.dump(2);
        stream.write(text.data(), static_cast<std::streamsize>(text.size()));
        if (!stream)
        {
            throw std::runtime_error("Failed while writing the bundle install manifest.");
        }
    }

    fs::remove(manifestPath, error);
    error.clear();
    fs::rename(tempPath, manifestPath, error);
    if (error)
    {
        fs::remove(tempPath, error);
        throw std::runtime_error("Failed to finalize the bundle install manifest.");
    }
}
} // namespace Stereo2Spatial::Detail::HuggingFaceBundleInstall
