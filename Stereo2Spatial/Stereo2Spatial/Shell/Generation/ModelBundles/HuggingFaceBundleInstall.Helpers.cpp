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
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace
{
namespace fs = std::filesystem;

constexpr std::wstring_view kRecommendedPolicyRelativePath =
    L"ReleasePolicy\\RecommendedHuggingFaceBundlePolicy.json";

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

Stereo2Spatial::ApprovedHuggingFaceBundlePolicy LoadApprovedBundlePolicyFromFile(fs::path const& policyPath)
{
    std::ifstream stream(policyPath, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open the recommended model policy file: " + policyPath.string());
    }

    auto const document = nlohmann::json::parse(stream, nullptr, true, true);
    if (!document.is_object())
    {
        throw std::runtime_error("Recommended model policy file was not a JSON object.");
    }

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

    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy policy;
    policy.repoId = winrt::to_hstring(document.value("repo_id", std::string{})).c_str();
    policy.requestedRevision = NormalizeImmutableRevision(
        winrt::to_hstring(document.value("requested_revision", std::string{})).c_str());
    policy.resolvedRevision = NormalizeImmutableRevision(
        winrt::to_hstring(document.value("resolved_revision", std::string{})).c_str());
    if (policy.repoId.empty())
    {
        throw std::runtime_error("Recommended model policy file did not define a repository ID.");
    }
    if (policy.requestedRevision != policy.resolvedRevision)
    {
        throw std::runtime_error("Recommended model policy file must pin the requested revision to the immutable resolved revision.");
    }

    auto const filesIt = document.find("files");
    if (filesIt == document.end() || !filesIt->is_array() || filesIt->empty())
    {
        throw std::runtime_error("Recommended model policy file did not define any approved files.");
    }

    policy.files.reserve(filesIt->size());
    for (auto const& file : *filesIt)
    {
        if (!file.is_object())
        {
            throw std::runtime_error("Recommended model policy file contained an invalid file entry.");
        }

        auto const relativePath = winrt::to_hstring(file.value("relative_path", std::string{})).c_str();
        auto const normalizedRelativePath = Stereo2Spatial::NormalizeHuggingFaceRelativePath(relativePath).generic_wstring();
        auto const sha256 = NormalizeSha256(
            winrt::to_hstring(file.value("sha256", std::string{})).c_str());
        auto const sizeBytes = file.value("size_bytes", static_cast<uint64_t>(0));
        if (sizeBytes == 0)
        {
            throw std::runtime_error("Recommended model policy file contained a zero-length file entry.");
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
