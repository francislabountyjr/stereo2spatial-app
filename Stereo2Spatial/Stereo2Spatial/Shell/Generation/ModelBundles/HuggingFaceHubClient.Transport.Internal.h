#pragma once

#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"

#include <Windows.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Web.Http.h>

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Stereo2Spatial::Detail::HuggingFaceHubTransport
{
inline constexpr uint32_t kDownloadChunkSize = 64 * 1024;
inline constexpr uint32_t kFileRequestHeaderTimeoutMs = 120'000;
inline constexpr uint32_t kFileStreamOpenTimeoutMs = 120'000;
inline constexpr uint32_t kStreamReadIdleTimeoutMs = 300'000;
inline constexpr uint32_t kMaxHttpAttempts = 3;
inline constexpr uint32_t kRetryBackoffMs = 750;
inline constexpr uint32_t kAsyncPollIntervalMs = 100;

class HttpRequestException final : public std::runtime_error
{
  public:
    HttpRequestException(
        std::string message,
        bool transient,
        std::optional<winrt::Windows::Web::Http::HttpStatusCode> statusCode = std::nullopt)
        : std::runtime_error(std::move(message)), m_transient(transient), m_statusCode(statusCode)
    {
    }

    [[nodiscard]] bool transient() const noexcept
    {
        return m_transient;
    }

    [[nodiscard]] std::optional<winrt::Windows::Web::Http::HttpStatusCode> statusCode() const noexcept
    {
        return m_statusCode;
    }

  private:
    bool m_transient = false;
    std::optional<winrt::Windows::Web::Http::HttpStatusCode> m_statusCode;
};

[[nodiscard]] inline std::string ToUtf8(std::wstring_view value)
{
    return winrt::to_string(winrt::hstring{value});
}

[[nodiscard]] inline std::string HResultHexString(winrt::hresult const code)
{
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setw(8) << std::setfill('0')
           << static_cast<uint32_t>(code.value);
    return stream.str();
}

inline void ThrowIfHuggingFaceCancelled(
    HuggingFaceCancellationCallback const& cancellationCallback,
    std::string_view detail = "The Hugging Face operation was cancelled.")
{
    if (cancellationCallback && cancellationCallback())
    {
        throw HuggingFaceOperationCancelledException(std::string(detail));
    }
}

inline void SleepBeforeRetry(
    uint32_t attempt,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    auto remainingMs = kRetryBackoffMs * attempt;
    while (remainingMs > 0)
    {
        ThrowIfHuggingFaceCancelled(
            cancellationCallback,
            "The Hugging Face operation was cancelled while waiting to retry.");

        auto const sliceMs = std::min<uint32_t>(remainingMs, kAsyncPollIntervalMs);
        ::Sleep(sliceMs);
        remainingMs -= sliceMs;
    }
}

template <typename TAsync>
auto AwaitAsyncResult(
    TAsync const& operation,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    auto completion = std::make_shared<winrt::handle>(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!completion->get())
    {
        throw std::runtime_error("Failed to allocate an async completion event.");
    }

    operation.Completed([completion](auto&&, auto&&) noexcept
                        {
            if (completion->get())
            {
                ::SetEvent(completion->get());
            } });

    auto remainingMs = timeoutMs.value_or(0);
    while (true)
    {
        if (cancellationCallback && cancellationCallback())
        {
            operation.Cancel();
            throw HuggingFaceOperationCancelledException(
                ToUtf8(action) + " was cancelled.");
        }

        auto const waitSliceMs =
            timeoutMs.has_value()
                ? std::min<uint32_t>(remainingMs, kAsyncPollIntervalMs)
                : kAsyncPollIntervalMs;
        auto const waitResult = ::WaitForSingleObject(completion->get(), waitSliceMs);
        if (waitResult == WAIT_OBJECT_0)
        {
            break;
        }

        if (waitResult != WAIT_TIMEOUT)
        {
            operation.Cancel();
            throw std::runtime_error(ToUtf8(action) + " failed while waiting for completion.");
        }

        if (timeoutMs.has_value() && remainingMs <= waitSliceMs)
        {
            operation.Cancel();
            throw HttpRequestException(
                ToUtf8(action) + " timed out after " + std::to_string(timeoutMs.value()) + " ms.",
                true);
        }

        if (timeoutMs.has_value())
        {
            remainingMs -= waitSliceMs;
        }
    }

    auto const status = operation.Status();
    if (status == winrt::Windows::Foundation::AsyncStatus::Completed)
    {
        return operation.GetResults();
    }

    if (status == winrt::Windows::Foundation::AsyncStatus::Canceled)
    {
        ThrowIfHuggingFaceCancelled(
            cancellationCallback,
            ToUtf8(action) + " was cancelled.");
        throw HttpRequestException(ToUtf8(action) + " was canceled.", true);
    }

    if (status == winrt::Windows::Foundation::AsyncStatus::Error)
    {
        auto const errorCode = operation.ErrorCode();
        throw HttpRequestException(
            ToUtf8(action) + " failed with HRESULT " + HResultHexString(errorCode) + ".",
            true);
    }

    throw HttpRequestException(ToUtf8(action) + " did not reach a terminal status.", true);
}

[[nodiscard]] winrt::Windows::Web::Http::HttpClient CreateHttpClient(std::wstring_view accessToken);
[[nodiscard]] std::wstring BuildRepositoryResolveUri(
    HuggingFaceRepositoryType repositoryType,
    std::wstring_view repoId,
    std::wstring_view revision,
    std::wstring_view relativePath);
[[nodiscard]] winrt::Windows::Web::Http::HttpResponseMessage SendGetRequestOnce(
    winrt::Windows::Web::Http::HttpClient const& client,
    std::wstring_view uri,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    HuggingFaceCancellationCallback const& cancellationCallback,
    winrt::Windows::Web::Http::HttpCompletionOption completionOption =
        winrt::Windows::Web::Http::HttpCompletionOption::ResponseContentRead,
    std::optional<uint64_t> rangeStart = std::nullopt);
[[nodiscard]] winrt::Windows::Web::Http::HttpResponseMessage SendGetRequestWithRetry(
    winrt::Windows::Web::Http::HttpClient const& client,
    std::wstring_view uri,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    HuggingFaceCancellationCallback const& cancellationCallback);
} // namespace Stereo2Spatial::Detail::HuggingFaceHubTransport
