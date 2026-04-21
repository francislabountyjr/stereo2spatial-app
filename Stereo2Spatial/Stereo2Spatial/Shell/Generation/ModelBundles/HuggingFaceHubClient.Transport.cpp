#include "pch.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.Transport.Internal.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"
#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Web.Http.Filters.h>
#include <winrt/Windows.Web.Http.Headers.h>

using namespace winrt;
using namespace Windows::ApplicationModel;
using namespace Windows::Web::Http;
using namespace Windows::Web::Http::Filters;
using namespace Windows::Web::Http::Headers;

namespace Stereo2Spatial
{
std::vector<HuggingFaceRepositorySnapshotFile> ParseHuggingFaceRepositoryTreeEntries(
    nlohmann::json const& payload);
}

namespace
{
constexpr uint32_t kApiRequestTimeoutMs = 30'000;
constexpr uint32_t kErrorBodyTimeoutMs = 5'000;

namespace TransportDetail = Stereo2Spatial::Detail::HuggingFaceHubTransport;

std::wstring TrimmedOrMain(std::wstring_view value)
{
    auto start = value.find_first_not_of(L" \t\r\n");
    if (start == std::wstring_view::npos)
    {
        return L"main";
    }

    auto end = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(start, end - start + 1));
}

std::wstring Trimmed(std::wstring_view value)
{
    auto start = value.find_first_not_of(L" \t\r\n");
    if (start == std::wstring_view::npos)
    {
        return {};
    }

    auto end = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(start, end - start + 1));
}

std::wstring NormalizeUserAgentToken(
    std::wstring_view value,
    std::wstring_view fallback)
{
    auto normalized = Trimmed(value);
    if (normalized.empty())
    {
        normalized = std::wstring(fallback);
    }

    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            auto const isAlphaNumeric =
                (character >= L'A' && character <= L'Z') ||
                (character >= L'a' && character <= L'z') ||
                (character >= L'0' && character <= L'9');
            auto const isAllowedPunctuation =
                character == L'.' ||
                character == L'-' ||
                character == L'_';
            return isAlphaNumeric || isAllowedPunctuation ? character : L'-';
        });
    return normalized;
}

std::wstring CurrentPackageVersion()
{
    try
    {
        auto const version = Package::Current().Id().Version();
        return std::to_wstring(version.Major) + L"." +
               std::to_wstring(version.Minor) + L"." +
               std::to_wstring(version.Build) + L"." +
               std::to_wstring(version.Revision);
    }
    catch (...)
    {
        return L"unknown";
    }
}

std::wstring CurrentPackageIdentityName()
{
    try
    {
        return std::wstring(Package::Current().Id().Name());
    }
    catch (...)
    {
        return {};
    }
}

std::wstring DetectPackageChannel(std::wstring_view packageIdentityName)
{
    auto const trimmedIdentity = Trimmed(packageIdentityName);
    if (trimmedIdentity.empty())
    {
        return L"unknown";
    }

    auto normalizedLowerIdentity = NormalizeUserAgentToken(trimmedIdentity, L"unknown");
    std::transform(
        normalizedLowerIdentity.begin(),
        normalizedLowerIdentity.end(),
        normalizedLowerIdentity.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    if (normalizedLowerIdentity.size() >= 11 &&
        normalizedLowerIdentity.compare(
            normalizedLowerIdentity.size() - 11,
            11,
            L".automation") == 0)
    {
        return L"automation";
    }
    if (normalizedLowerIdentity.size() >= 4 &&
        normalizedLowerIdentity.compare(
            normalizedLowerIdentity.size() - 4,
            4,
            L".dev") == 0)
    {
        return L"dev";
    }

    return L"store";
}

std::wstring ToWide(std::string_view value)
{
    return std::wstring(winrt::to_hstring(value));
}

std::string UrlEncodeComponent(std::wstring_view value)
{
    auto const utf8 = TransportDetail::ToUtf8(value);

    std::ostringstream stream;
    stream.fill('0');
    stream << std::uppercase << std::hex;
    for (unsigned char const byte : utf8)
    {
        auto const isUnreserved =
            (byte >= 'A' && byte <= 'Z') ||
            (byte >= 'a' && byte <= 'z') ||
            (byte >= '0' && byte <= '9') ||
            byte == '-' ||
            byte == '_' ||
            byte == '.' ||
            byte == '~';

        if (isUnreserved)
        {
            stream << static_cast<char>(byte);
        }
        else
        {
            stream << '%' << std::setw(2) << static_cast<int>(byte);
        }
    }

    return stream.str();
}

std::string EncodePathSegments(std::wstring_view value)
{
    std::ostringstream stream;
    size_t position = 0;
    bool first = true;

    while (position <= value.size())
    {
        auto const next = value.find_first_of(L"/\\", position);
        auto const segment =
            next == std::wstring_view::npos
                ? value.substr(position)
                : value.substr(position, next - position);

        if (!segment.empty())
        {
            if (!first)
            {
                stream << '/';
            }
            stream << UrlEncodeComponent(segment);
            first = false;
        }

        if (next == std::wstring_view::npos)
        {
            break;
        }

        position = next + 1;
    }

    return stream.str();
}

std::string RepositoryKindSegment(Stereo2Spatial::HuggingFaceRepositoryType repositoryType)
{
    return repositoryType == Stereo2Spatial::HuggingFaceRepositoryType::Dataset
               ? "datasets"
               : "models";
}

std::string RepositoryResolvePrefix(Stereo2Spatial::HuggingFaceRepositoryType repositoryType)
{
    return repositoryType == Stereo2Spatial::HuggingFaceRepositoryType::Dataset
               ? "datasets/"
               : "";
}

std::wstring BuildRepositoryApiUri(
    Stereo2Spatial::HuggingFaceRepositoryType repositoryType,
    std::wstring_view repoId,
    std::wstring_view revision)
{
    auto const normalizedRevision = TrimmedOrMain(revision);
    return ToWide(
        "https://huggingface.co/api/" +
        RepositoryKindSegment(repositoryType) +
        "/" +
        EncodePathSegments(repoId) +
        "?revision=" +
        UrlEncodeComponent(normalizedRevision));
}

std::wstring BuildRepositoryTreeUri(
    Stereo2Spatial::HuggingFaceRepositoryType repositoryType,
    std::wstring_view repoId,
    std::wstring_view revision)
{
    auto const normalizedRevision = TrimmedOrMain(revision);
    return ToWide(
        "https://huggingface.co/api/" +
        RepositoryKindSegment(repositoryType) +
        "/" +
        EncodePathSegments(repoId) +
        "/tree/" +
        UrlEncodeComponent(normalizedRevision) +
        "?recursive=1&expand=1");
}

bool IsTransientHttpStatus(HttpStatusCode const statusCode)
{
    switch (statusCode)
    {
    case HttpStatusCode::RequestTimeout:
    case HttpStatusCode::TooManyRequests:
    case HttpStatusCode::InternalServerError:
    case HttpStatusCode::BadGateway:
    case HttpStatusCode::ServiceUnavailable:
    case HttpStatusCode::GatewayTimeout:
        return true;
    default:
        return false;
    }
}

std::string TryReadUtf8Body(
    HttpResponseMessage const& response,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    try
    {
        auto const text = TransportDetail::AwaitAsyncResult(
            response.Content().ReadAsStringAsync(),
            kErrorBodyTimeoutMs,
            L"Reading the HTTP response body",
            cancellationCallback);
        return TransportDetail::ToUtf8(text.c_str());
    }
    catch (...)
    {
        return {};
    }
}

TransportDetail::HttpRequestException BuildHttpError(
    std::wstring_view action,
    HttpResponseMessage const& response,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    auto message = TryReadUtf8Body(response, cancellationCallback);
    std::ostringstream stream;
    stream << TransportDetail::ToUtf8(action) << " failed with HTTP " << static_cast<int>(response.StatusCode());
    if (!message.empty())
    {
        stream << ": " << message;
    }
    return TransportDetail::HttpRequestException(
        stream.str(),
        IsTransientHttpStatus(response.StatusCode()),
        response.StatusCode());
}

HttpResponseMessage SendGetRequestWithRetry(
    HttpClient const& client,
    std::wstring_view uri,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback);

Stereo2Spatial::HuggingFaceRepositorySnapshot InspectRepositoryCore(
    Stereo2Spatial::HuggingFaceRepositoryType repositoryType,
    std::wstring_view repoId,
    std::wstring_view revision,
    std::wstring_view accessToken,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    auto const normalizedRepoId = Trimmed(repoId);
    if (normalizedRepoId.empty())
    {
        throw std::runtime_error("Hugging Face repo ID must not be empty.");
    }

    auto const normalizedRevision = TrimmedOrMain(revision);
    auto const response = TransportDetail::SendGetRequestWithRetry(
        TransportDetail::CreateHttpClient(accessToken),
        BuildRepositoryApiUri(repositoryType, normalizedRepoId, normalizedRevision),
        kApiRequestTimeoutMs,
        L"Inspecting the Hugging Face repository",
        cancellationCallback);

    TransportDetail::ThrowIfHuggingFaceCancelled(
        cancellationCallback,
        "The Hugging Face repository inspection was cancelled before parsing the response.");
    auto const payload = nlohmann::json::parse(TryReadUtf8Body(response, cancellationCallback));
    if (!payload.is_object())
    {
        throw std::runtime_error("Hugging Face repository response was not a JSON object.");
    }

    Stereo2Spatial::HuggingFaceRepositorySnapshot snapshot;
    snapshot.repositoryType = repositoryType;
    snapshot.repoId = normalizedRepoId;
    snapshot.revision = normalizedRevision;

    std::wstring inspectedResolvedRevision;
    if (auto const sha = payload.find("sha"); sha != payload.end() && sha->is_string())
    {
        inspectedResolvedRevision = ToWide(sha->get<std::string>());
    }
    snapshot.resolvedRevision = Stereo2Spatial::ResolveHuggingFaceResolvedRevision(
        normalizedRevision,
        inspectedResolvedRevision);

    auto const treeResponse = TransportDetail::SendGetRequestWithRetry(
        TransportDetail::CreateHttpClient(accessToken),
        BuildRepositoryTreeUri(repositoryType, normalizedRepoId, snapshot.resolvedRevision),
        kApiRequestTimeoutMs,
        L"Inspecting the Hugging Face repository tree",
        cancellationCallback);
    TransportDetail::ThrowIfHuggingFaceCancelled(
        cancellationCallback,
        "The Hugging Face repository inspection was cancelled before parsing the file tree.");
    auto const treePayload = nlohmann::json::parse(TryReadUtf8Body(treeResponse, cancellationCallback));
    snapshot.files = Stereo2Spatial::ParseHuggingFaceRepositoryTreeEntries(treePayload);

    return Stereo2Spatial::NormalizeHuggingFaceRepositorySnapshot(std::move(snapshot));
}
} // namespace

namespace Stereo2Spatial::Detail::HuggingFaceHubTransport
{
std::wstring BuildRepositoryResolveUri(
    HuggingFaceRepositoryType repositoryType,
    std::wstring_view repoId,
    std::wstring_view revision,
    std::wstring_view relativePath)
{
    return ToWide(
        "https://huggingface.co/" +
        RepositoryResolvePrefix(repositoryType) +
        EncodePathSegments(repoId) +
        "/resolve/" +
        UrlEncodeComponent(revision) +
        "/" +
        EncodePathSegments(relativePath));
}

HttpClient CreateHttpClient(std::wstring_view accessToken)
{
    HttpBaseProtocolFilter filter;
    filter.AllowUI(false);
    filter.AllowAutoRedirect(true);
    filter.AutomaticDecompression(true);
    filter.CacheControl().ReadBehavior(HttpCacheReadBehavior::NoCache);
    filter.CacheControl().WriteBehavior(HttpCacheWriteBehavior::NoCache);
    filter.CookieUsageBehavior(HttpCookieUsageBehavior::NoCookies);

    HttpClient client{filter};
    client.DefaultRequestHeaders().UserAgent().TryParseAdd(
        hstring{
            Stereo2Spatial::Detail::BuildHuggingFaceUserAgent(
                CurrentPackageVersion(),
                DetectPackageChannel(CurrentPackageIdentityName()))});

    auto const token = Trimmed(accessToken);
    if (!token.empty())
    {
        client.DefaultRequestHeaders().Authorization(
            HttpCredentialsHeaderValue{L"Bearer", hstring{token}});
    }

    return client;
}

HttpResponseMessage SendGetRequestOnce(
    HttpClient const& client,
    std::wstring_view uri,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    HuggingFaceCancellationCallback const& cancellationCallback,
    HttpCompletionOption const completionOption,
    std::optional<uint64_t> const rangeStart)
{
    ThrowIfHuggingFaceCancelled(cancellationCallback, ToUtf8(action) + " was cancelled before the request started.");
    HttpRequestMessage request{HttpMethod::Get(), Windows::Foundation::Uri{hstring{uri}}};
    if (rangeStart.has_value())
    {
        auto const rangeHeader = L"bytes=" + std::to_wstring(*rangeStart) + L"-";
        if (!request.Headers().TryAppendWithoutValidation(L"Range", hstring{rangeHeader}))
        {
            throw std::runtime_error("Failed to apply the HTTP range header to the repository file request.");
        }
    }
    auto const response = AwaitAsyncResult(
        client.SendRequestAsync(request, completionOption),
        timeoutMs,
        action,
        cancellationCallback);
    if (!response.IsSuccessStatusCode())
    {
        throw BuildHttpError(action, response, cancellationCallback);
    }

    return response;
}

HttpResponseMessage SendGetRequestWithRetry(
    HttpClient const& client,
    std::wstring_view uri,
    std::optional<uint32_t> const timeoutMs,
    std::wstring_view action,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    std::string lastError;
    bool exhaustedTransientRetries = false;

    for (uint32_t attempt = 1; attempt <= kMaxHttpAttempts; ++attempt)
    {
        ThrowIfHuggingFaceCancelled(cancellationCallback, ToUtf8(action) + " was cancelled before retry completion.");
        try
        {
            return SendGetRequestOnce(client, uri, timeoutMs, action, cancellationCallback);
        }
        catch (HttpRequestException const& error)
        {
            lastError = error.what();
            exhaustedTransientRetries = error.transient();
            if (!error.transient() || attempt == kMaxHttpAttempts)
            {
                break;
            }
        }

        SleepBeforeRetry(attempt, cancellationCallback);
    }

    if (exhaustedTransientRetries)
    {
        throw std::runtime_error(lastError + " Retries exhausted.");
    }

    throw std::runtime_error(lastError.empty() ? "HTTP GET failed." : lastError);
}
} // namespace Stereo2Spatial::Detail::HuggingFaceHubTransport

namespace Stereo2Spatial
{
HuggingFaceRepositorySnapshot InspectHuggingFaceRepository(
    std::wstring_view repoId,
    std::wstring_view revision,
    std::wstring_view accessToken,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    std::string modelError;
    try
    {
        return InspectRepositoryCore(
            HuggingFaceRepositoryType::Model,
            repoId,
            revision,
            accessToken,
            cancellationCallback);
    }
    catch (HuggingFaceOperationCancelledException const&)
    {
        throw;
    }
    catch (std::exception const& error)
    {
        modelError = error.what();
    }
    catch (...)
    {
        modelError = "Unknown model-repository inspection failure.";
    }

    try
    {
        return InspectRepositoryCore(
            HuggingFaceRepositoryType::Dataset,
            repoId,
            revision,
            accessToken,
            cancellationCallback);
    }
    catch (HuggingFaceOperationCancelledException const&)
    {
        throw;
    }
    catch (std::exception const& error)
    {
        throw std::runtime_error(
            "Hugging Face repository inspection failed. Model lookup: " +
            modelError +
            " Dataset lookup: " +
            std::string(error.what()));
    }
}
} // namespace Stereo2Spatial
