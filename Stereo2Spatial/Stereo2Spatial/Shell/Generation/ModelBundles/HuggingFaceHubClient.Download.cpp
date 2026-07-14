#include "pch.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.Transport.Internal.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"
#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <winrt/Windows.Storage.Streams.h>

using namespace winrt;
using namespace Windows::Storage::Streams;
using namespace Windows::Web::Http;

namespace
{
namespace fs = std::filesystem;
namespace TransportDetail = Stereo2Spatial::Detail::HuggingFaceHubTransport;

constexpr std::wstring_view kPartialDownloadSuffix = L".part";

fs::path PartialDownloadPathFor(fs::path const& destinationPath)
{
    auto tempPath = destinationPath;
    tempPath += kPartialDownloadSuffix;
    return tempPath;
}

fs::path PartialDownloadPathFor(
    fs::path const& destinationPath,
    int const suffix)
{
    auto tempPath = PartialDownloadPathFor(destinationPath);
    if (suffix > 1)
    {
        tempPath += L"." + std::to_wstring(suffix);
    }
    return tempPath;
}

void StreamResponseToFile(
    HttpResponseMessage const& response,
    fs::path const& destinationPath,
    fs::path const& temporaryPath,
    uint64_t expectedSize,
    uint64_t requestedResumeOffset,
    uint32_t readTimeoutMs,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    std::error_code error;
    fs::create_directories(destinationPath.parent_path(), error);
    if (error)
    {
        throw std::runtime_error(
            "Failed to create destination directory: " + destinationPath.parent_path().string());
    }

    auto const appendToPartial =
        requestedResumeOffset > 0 &&
        response.StatusCode() == HttpStatusCode::PartialContent;
    auto const openMode =
        std::ios::binary |
        (appendToPartial ? std::ios::app : std::ios::trunc);
    std::ofstream output(temporaryPath, openMode);
    if (!output)
    {
        throw std::runtime_error("Failed to open destination file for write: " + destinationPath.string());
    }

    try
    {
        TransportDetail::ThrowIfHuggingFaceCancelled(
            cancellationCallback,
            "The Hugging Face download was cancelled before the file stream opened.");
        auto const stream = TransportDetail::AwaitAsyncResult(
            response.Content().ReadAsInputStreamAsync(),
            TransportDetail::kFileStreamOpenTimeoutMs,
            L"Opening the downloaded file stream",
            cancellationCallback);

        while (true)
        {
            TransportDetail::ThrowIfHuggingFaceCancelled(
                cancellationCallback,
                "The Hugging Face download was cancelled while reading a repository file.");
            Buffer buffer(TransportDetail::kDownloadChunkSize);
            auto const loaded = TransportDetail::AwaitAsyncResult(
                stream.ReadAsync(buffer, TransportDetail::kDownloadChunkSize, InputStreamOptions::Partial),
                readTimeoutMs,
                L"Reading the downloaded file stream",
                cancellationCallback);
            auto const loadedBytes = loaded.Length();
            if (loadedBytes == 0)
            {
                break;
            }

            auto reader = DataReader::FromBuffer(loaded);
            std::vector<uint8_t> bytes(loadedBytes);
            reader.ReadBytes(bytes);
            output.write(
                reinterpret_cast<char const*>(bytes.data()),
                static_cast<std::streamsize>(bytes.size()));
            if (!output)
            {
                throw std::runtime_error("Failed while writing file: " + destinationPath.string());
            }
        }

        output.flush();
        output.close();
        if (!output)
        {
            throw std::runtime_error("Failed to flush the downloaded file: " + destinationPath.string());
        }
    }
    catch (...)
    {
        output.close();
        throw;
    }

    fs::remove(destinationPath, error);
    error.clear();
    fs::rename(temporaryPath, destinationPath, error);
    if (error)
    {
        fs::remove(temporaryPath, error);
        throw std::runtime_error("Failed to finalize downloaded file: " + destinationPath.string());
    }

    auto const finalSize = fs::file_size(destinationPath, error);
    if (error || finalSize != expectedSize)
    {
        std::error_code cleanupError;
        fs::remove(destinationPath, cleanupError);
        throw std::runtime_error(
            "Downloaded file size did not match the repository metadata for: " +
            destinationPath.string());
    }
}

void DownloadFileWithRetry(
    HttpClient const& client,
    std::wstring_view uri,
    fs::path const& destinationPath,
    uint64_t expectedSize,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    std::string lastError;
    bool exhaustedTransientRetries = false;

    for (uint32_t attempt = 1; attempt <= TransportDetail::kMaxHttpAttempts; ++attempt)
    {
        TransportDetail::ThrowIfHuggingFaceCancelled(
            cancellationCallback,
            "The Hugging Face repository file download was cancelled before retry completion.");
        auto const downloadPlan =
            Stereo2Spatial::Detail::PrepareHuggingFacePartialDownloadPlan(
                destinationPath,
                expectedSize);
        auto const rangeStart =
            downloadPlan.resumeOffset > 0
                ? std::optional<uint64_t>{downloadPlan.resumeOffset}
                : std::nullopt;
        try
        {
            auto const response = TransportDetail::SendGetRequestOnce(
                client,
                uri,
                TransportDetail::kFileRequestHeaderTimeoutMs,
                L"Downloading a Hugging Face repository file",
                cancellationCallback,
                HttpCompletionOption::ResponseHeadersRead,
                rangeStart);
            StreamResponseToFile(
                response,
                destinationPath,
                downloadPlan.temporaryPath,
                expectedSize,
                downloadPlan.resumeOffset,
                TransportDetail::kStreamReadIdleTimeoutMs,
                cancellationCallback);
            return;
        }
        catch (TransportDetail::HttpRequestException const& error)
        {
            lastError = error.what();
            exhaustedTransientRetries = error.transient();
            if (rangeStart.has_value() &&
                error.statusCode().has_value() &&
                *error.statusCode() == HttpStatusCode::RequestedRangeNotSatisfiable)
            {
                std::error_code cleanupError;
                fs::remove_all(downloadPlan.temporaryPath, cleanupError);
                if (cleanupError)
                {
                    throw std::runtime_error(
                        "Failed to reset a partially downloaded repository file after the server rejected the resume range.");
                }

                exhaustedTransientRetries = false;
                continue;
            }
            if (!error.transient() || attempt == TransportDetail::kMaxHttpAttempts)
            {
                break;
            }
        }

        TransportDetail::SleepBeforeRetry(attempt, cancellationCallback);
    }

    if (exhaustedTransientRetries)
    {
        throw std::runtime_error(lastError + " Retries exhausted.");
    }

    throw std::runtime_error(
        lastError.empty()
            ? "Downloading a Hugging Face repository file failed."
            : lastError);
}
} // namespace

namespace Stereo2Spatial::Detail
{
HuggingFacePartialDownloadPlan PrepareHuggingFacePartialDownloadPlan(
    fs::path const& destinationPath,
    uint64_t const expectedSize)
{
    std::error_code error;
    auto const parentPath = destinationPath.parent_path();
    if (!parentPath.empty())
    {
        fs::create_directories(parentPath, error);
        if (error)
        {
            throw std::runtime_error(
                "Failed to prepare the repository file download folder: " +
                destinationPath.string());
        }
    }

    std::optional<std::wstring> firstFailure;
    for (int suffix = 1; suffix < 1000; ++suffix)
    {
        HuggingFacePartialDownloadPlan plan;
        plan.temporaryPath = PartialDownloadPathFor(destinationPath, suffix);

        error.clear();
        auto const status = fs::symlink_status(plan.temporaryPath, error);
        if (error)
        {
            if (error == std::errc::no_such_file_or_directory)
            {
                return plan;
            }

            if (!firstFailure.has_value())
            {
                firstFailure = L"Failed to inspect the partially downloaded repository file: " +
                               destinationPath.native() +
                               L" (" +
                               winrt::to_hstring(error.message()).c_str() +
                               L")";
            }
            continue;
        }
        if (!fs::exists(status))
        {
            return plan;
        }

        std::error_code cleanupError;
        auto const resetPartialDownload =
            [&]() -> bool
        {
            cleanupError.clear();
            fs::remove_all(plan.temporaryPath, cleanupError);
            return !cleanupError;
        };

        if (!fs::is_regular_file(status))
        {
            if (resetPartialDownload())
            {
                return plan;
            }

            if (!firstFailure.has_value())
            {
                firstFailure = L"Failed to reset the partially downloaded repository file: " +
                               plan.temporaryPath.native() +
                               L" (" +
                               winrt::to_hstring(cleanupError.message()).c_str() +
                               L")";
            }
            continue;
        }

        auto const partialSize = fs::file_size(plan.temporaryPath, error);
        if (error)
        {
            if (!firstFailure.has_value())
            {
                firstFailure = L"Failed to read the partially downloaded repository file size: " +
                               plan.temporaryPath.native() +
                               L" (" +
                               winrt::to_hstring(error.message()).c_str() +
                               L")";
            }
            continue;
        }

        if (partialSize == 0 || partialSize >= expectedSize)
        {
            if (resetPartialDownload())
            {
                return plan;
            }

            if (!firstFailure.has_value())
            {
                firstFailure = L"Failed to reset the partially downloaded repository file: " +
                               plan.temporaryPath.native() +
                               L" (" +
                               winrt::to_hstring(cleanupError.message()).c_str() +
                               L")";
            }
            continue;
        }

        plan.resumeOffset = partialSize;
        return plan;
    }

    throw std::runtime_error(
        winrt::to_string(firstFailure.value_or(
            L"Failed to prepare the partially downloaded repository file state.")));
}
} // namespace Stereo2Spatial::Detail

namespace Stereo2Spatial
{
void DownloadHuggingFaceRepositorySnapshot(
    HuggingFaceRepositorySnapshot const& snapshot,
    fs::path const& destinationRoot,
    std::wstring_view accessToken,
    HuggingFaceDownloadProgressCallback const& progressCallback,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    auto const normalizedSnapshot =
        NormalizeHuggingFaceRepositorySnapshot(snapshot);

    auto const client = Detail::HuggingFaceHubTransport::CreateHttpClient(accessToken);
    std::error_code error;
    fs::create_directories(destinationRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to create Hugging Face destination root.");
    }

    uint32_t completedFileCount = 0;
    auto const totalFileCount = static_cast<uint32_t>(normalizedSnapshot.files.size());
    auto const resolvedRevision =
        normalizedSnapshot.resolvedRevision.empty()
            ? normalizedSnapshot.revision
            : normalizedSnapshot.resolvedRevision;

    for (auto const& file : normalizedSnapshot.files)
    {
        Detail::HuggingFaceHubTransport::ThrowIfHuggingFaceCancelled(
            cancellationCallback,
            "The Hugging Face repository snapshot download was cancelled before the next file started.");
        auto const normalizedRelativePath =
            Stereo2Spatial::NormalizeHuggingFaceRelativePath(file.relativePath);

        if (progressCallback)
        {
            progressCallback({
                .headline = L"Downloading model",
                .detail = L"Downloading model files...",
                .completedFileCount = completedFileCount,
                .totalFileCount = totalFileCount,
            });
        }

        auto const destinationPath = destinationRoot / normalizedRelativePath;
        DownloadFileWithRetry(
            client,
            Detail::HuggingFaceHubTransport::BuildRepositoryResolveUri(
                normalizedSnapshot.repositoryType,
                normalizedSnapshot.repoId,
                resolvedRevision,
                normalizedRelativePath.generic_wstring()),
            destinationPath,
            file.sizeBytes,
            cancellationCallback);
        ++completedFileCount;

        if (progressCallback)
        {
            progressCallback({
                .headline = L"Downloading model",
                .detail = completedFileCount == totalFileCount
                              ? L"Download complete. Checking the model..."
                              : L"Downloading model files...",
                .completedFileCount = completedFileCount,
                .totalFileCount = totalFileCount,
            });
        }
    }
}
} // namespace Stereo2Spatial
