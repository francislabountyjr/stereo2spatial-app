#include "DiagnosticsService.Internal.h"

#include "App/LaunchOverrides.h"

#include <windows.h>
#include <ShlObj_core.h>

#include <algorithm>
#include <chrono>
#include <cwctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.h>
#include <wil/resource.h>

#pragma comment(lib, "shell32.lib")

namespace
{
using namespace Stereo2Spatial::DiagnosticsDetail;

std::wstring DiagnosticsRootOverrideFromEnvironment()
{
    auto const requiredSize = ::GetEnvironmentVariableW(
        L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
        nullptr,
        0);
    if (requiredSize <= 1)
    {
        return {};
    }

    std::wstring value(requiredSize - 1, L'\0');
    auto const written = ::GetEnvironmentVariableW(
        L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
        value.data(),
        requiredSize);
    if (written == 0 || written >= requiredSize)
    {
        return {};
    }

    return value;
}

std::wstring ResolveDiagnosticsRootPath()
{
    if (auto const overridePath = DiagnosticsRootOverrideFromEnvironment(); !overridePath.empty())
    {
        return overridePath;
    }

    try
    {
        return std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
    }
    catch (...)
    {
    }

    wil::unique_cotaskmem_string localAppDataPath;
    if (SUCCEEDED(::SHGetKnownFolderPath(
            FOLDERID_LocalAppData,
            KF_FLAG_DEFAULT,
            nullptr,
            wil::out_param(localAppDataPath))))
    {
        return (fs::path(localAppDataPath.get()) / L"Stereo2Spatial").native();
    }

    std::error_code error;
    auto fallbackRoot = fs::temp_directory_path(error);
    if (error)
    {
        fallbackRoot = fs::current_path(error);
    }

    return (fallbackRoot / L"Stereo2Spatial").native();
}

std::wstring ProcessImagePath()
{
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');
    while (true)
    {
        auto const length = ::GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0)
        {
            return L"Stereo2Spatial.exe";
        }

        if (length < buffer.size() - 1)
        {
            return std::wstring(buffer.data(), length);
        }

        buffer.resize(buffer.size() * 2, L'\0');
    }
}

std::wstring PackageVersionString()
{
    try
    {
        auto const version = winrt::Windows::ApplicationModel::Package::Current().Id().Version();
        std::wostringstream stream;
        stream << version.Major << L'.'
               << version.Minor << L'.'
               << version.Build << L'.'
               << version.Revision;
        return stream.str();
    }
    catch (...)
    {
        return L"unknown";
    }
}

std::wstring PackageFullName()
{
    try
    {
        return std::wstring(winrt::Windows::ApplicationModel::Package::Current().Id().FullName());
    }
    catch (...)
    {
        return L"unavailable";
    }
}

std::wstring PackageIdentityName()
{
    try
    {
        return std::wstring(winrt::Windows::ApplicationModel::Package::Current().Id().Name());
    }
    catch (...)
    {
        return {};
    }
}

std::wstring NormalizeToken(std::wstring_view value)
{
    std::wstring normalized(value);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

bool NormalizedTokenEndsWith(
    std::wstring_view value,
    std::wstring_view suffix)
{
    auto const normalizedValue = NormalizeToken(value);
    auto const normalizedSuffix = NormalizeToken(suffix);
    if (normalizedValue.size() < normalizedSuffix.size())
    {
        return false;
    }

    return normalizedValue.compare(
               normalizedValue.size() - normalizedSuffix.size(),
               normalizedSuffix.size(),
               normalizedSuffix) == 0;
}

bool CrashDumpCollectionSupportedForPackageIdentity(std::wstring_view packageIdentityName)
{
    if (packageIdentityName.empty())
    {
        return false;
    }

    return !NormalizedTokenEndsWith(packageIdentityName, L".Dev") &&
           !NormalizedTokenEndsWith(packageIdentityName, L".Automation");
}

std::wstring SessionToken()
{
    return UtcTimestamp(true) + L"-p" + std::to_wstring(::GetCurrentProcessId());
}

} // namespace

namespace Stereo2Spatial::DiagnosticsDetail
{
DiagnosticsRuntime& Runtime()
{
    static DiagnosticsRuntime runtime;
    return runtime;
}

std::wstring ResolveDiagnosticsRootPath()
{
    return ::ResolveDiagnosticsRootPath();
}

std::wstring ProcessImagePath()
{
    return ::ProcessImagePath();
}

std::wstring PackageVersionString()
{
    return ::PackageVersionString();
}

std::wstring PackageFullName()
{
    return ::PackageFullName();
}

std::wstring SessionToken()
{
    return ::SessionToken();
}

std::wstring ResolveStateRootPath()
{
    if (auto const overridePath = ::Stereo2Spatial::GetLaunchOverrides().stateRootPath; !overridePath.empty())
    {
        return overridePath;
    }

    try
    {
        return std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());
    }
    catch (...)
    {
    }

    return ResolveDiagnosticsRootPath();
}

std::wstring SettingStorageKey(std::wstring_view key)
{
    auto prefix = ::Stereo2Spatial::GetLaunchOverrides().settingsNamespace;
    while (!prefix.empty() &&
           (prefix.back() == L'.' || prefix.back() == L':' || prefix.back() == L' '))
    {
        prefix.pop_back();
    }

    if (prefix.empty())
    {
        return std::wstring(key);
    }

    prefix.push_back(L'.');
    prefix.append(key);
    return prefix;
}

bool StartupTracingEnabled()
{
    auto const packageIdentityName = PackageIdentityName();
    if (NormalizedTokenEndsWith(packageIdentityName, L".Automation"))
    {
        return true;
    }

    try
    {
        auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
        auto const stored = values.TryLookup(winrt::hstring{::Stereo2Spatial::DiagnosticsSettingStorageKey(L"collect_startup_traces")});
        if (!stored)
        {
            return false;
        }

        auto const propertyValue = stored.try_as<winrt::Windows::Foundation::IPropertyValue>();
        if (!propertyValue)
        {
            return false;
        }

        return propertyValue.GetBoolean();
    }
    catch (...)
    {
        return false;
    }
}

bool CrashDumpCollectionEnabled()
{
    if (!CrashDumpCollectionSupported())
    {
        return false;
    }

    try
    {
        auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
        auto const stored = values.TryLookup(winrt::hstring{::Stereo2Spatial::DiagnosticsSettingStorageKey(L"collect_crash_dumps")});
        if (!stored)
        {
            return false;
        }

        auto const propertyValue = stored.try_as<winrt::Windows::Foundation::IPropertyValue>();
        if (!propertyValue)
        {
            return false;
        }

        return propertyValue.GetBoolean();
    }
    catch (...)
    {
        return false;
    }
}

bool CrashDumpCollectionSupported()
{
    return CrashDumpCollectionSupportedForPackageIdentity(PackageIdentityName());
}

std::wstring UtcTimestamp(bool const compact)
{
    using namespace std::chrono;

    auto const now = system_clock::now();
    auto const millisecondsPart = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    auto const timeValue = system_clock::to_time_t(now);

    std::tm utcTime{};
    gmtime_s(&utcTime, &timeValue);

    std::wostringstream stream;
    stream.fill(L'0');
    if (compact)
    {
        stream << (utcTime.tm_year + 1900)
               << std::setw(2) << (utcTime.tm_mon + 1)
               << std::setw(2) << utcTime.tm_mday
               << L'T'
               << std::setw(2) << utcTime.tm_hour
               << std::setw(2) << utcTime.tm_min
               << std::setw(2) << utcTime.tm_sec
               << L'Z';
    }
    else
    {
        stream << (utcTime.tm_year + 1900)
               << L'-'
               << std::setw(2) << (utcTime.tm_mon + 1)
               << L'-'
               << std::setw(2) << utcTime.tm_mday
               << L'T'
               << std::setw(2) << utcTime.tm_hour
               << L':'
               << std::setw(2) << utcTime.tm_min
               << L':'
               << std::setw(2) << utcTime.tm_sec
               << L'.'
               << std::setw(3) << millisecondsPart.count()
               << L'Z';
    }

    return stream.str();
}

std::string ToUtf8(std::wstring_view value)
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
        return {};
    }

    std::string output(requiredSize, '\0');
    ::WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        output.data(),
        requiredSize,
        nullptr,
        nullptr);
    return output;
}

std::wstring ToWide(std::string_view value)
{
    return std::wstring(winrt::to_hstring(value));
}

std::wstring EscapeJson(std::wstring_view value)
{
    std::wstring escaped;
    escaped.reserve(value.size() + 16);

    for (wchar_t character : value)
    {
        switch (character)
        {
        case L'\\':
            escaped += L"\\\\";
            break;
        case L'"':
            escaped += L"\\\"";
            break;
        case L'\b':
            escaped += L"\\b";
            break;
        case L'\f':
            escaped += L"\\f";
            break;
        case L'\n':
            escaped += L"\\n";
            break;
        case L'\r':
            escaped += L"\\r";
            break;
        case L'\t':
            escaped += L"\\t";
            break;
        default:
            if (character >= 0 && character < 0x20)
            {
                std::wostringstream codePoint;
                codePoint << L"\\u"
                          << std::uppercase
                          << std::hex
                          << std::setw(4)
                          << std::setfill(L'0')
                          << static_cast<int>(character);
                escaped += codePoint.str();
            }
            else
            {
                escaped.push_back(character);
            }
            break;
        }
    }

    return escaped;
}

char const* SeverityToken(DiagnosticsSeverity const severity)
{
    switch (severity)
    {
    case DiagnosticsSeverity::Warning:
        return "warning";
    case DiagnosticsSeverity::Error:
        return "error";
    case DiagnosticsSeverity::Info:
    default:
        return "info";
    }
}

std::string JsonQuoted(std::wstring_view value)
{
    return "\"" + ToUtf8(EscapeJson(value)) + "\"";
}

fs::path SegmentLogPath(DiagnosticsRuntime const& runtime, uint32_t segment)
{
    auto filename = runtime.processImageName;
    if (filename.empty())
    {
        filename = L"Stereo2Spatial.exe";
    }

    auto const processStem = fs::path(filename).stem().native();
    auto segmentSuffix = std::wstring{};
    if (segment > 0)
    {
        segmentSuffix = L"-" + std::to_wstring(segment);
    }

    return runtime.logsRoot /
           (processStem + L"-" + runtime.sessionId + segmentSuffix + L".jsonl");
}

std::wstring HrResultDetails(winrt::hresult_error const& error)
{
    std::wostringstream stream;
    stream << L"HRESULT=0x"
           << std::uppercase
           << std::hex
           << std::setw(8)
           << std::setfill(L'0')
           << static_cast<uint32_t>(error.code().value)
           << L"; message="
           << std::wstring(error.message());
    return stream.str();
}
} // namespace Stereo2Spatial::DiagnosticsDetail

namespace Stereo2Spatial
{
} // namespace Stereo2Spatial
