#include "DiagnosticsService.Internal.h"

#include "Data/LibraryStateDatabase.h"
#include "Infrastructure/PathSecurity.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace
{
using namespace Stereo2Spatial::DiagnosticsDetail;

std::wstring RedactAbsolutePaths(std::wstring_view value)
{
    static std::wregex const extendedDrivePathPattern(LR"((\\\\\?\\[A-Za-z]:[\\/][^;\r\n"]+))");
    static std::wregex const extendedUncPathPattern(LR"((\\\\\?\\UNC\\[^;\r\n"]+))");
    static std::wregex const fileUriPattern(LR"((file:///[A-Za-z]:/[^\s\r\n"]+))");
    static std::wregex const drivePathPattern(LR"(([A-Za-z]:[\\/][^;\r\n"]+))");
    static std::wregex const uncPathPattern(LR"((\\\\[^;\r\n"]+))");

    auto redacted = std::regex_replace(std::wstring(value), extendedDrivePathPattern, L"<redacted-path>");
    redacted = std::regex_replace(redacted, extendedUncPathPattern, L"<redacted-path>");
    redacted = std::regex_replace(redacted, fileUriPattern, L"<redacted-path>");
    redacted = std::regex_replace(redacted, drivePathPattern, L"<redacted-path>");
    redacted = std::regex_replace(redacted, uncPathPattern, L"<redacted-path>");
    return redacted;
}

bool LooksLikeAbsolutePathValue(std::wstring_view value)
{
    if (value.size() >= 4 &&
        ((value[0] >= L'A' && value[0] <= L'Z') || (value[0] >= L'a' && value[0] <= L'z')) &&
        value[1] == L':' &&
        (value[2] == L'\\' || value[2] == L'/'))
    {
        return true;
    }

    auto const prefix = std::wstring(value);
    if (prefix.rfind(L"\\\\?\\", 0) == 0 ||
        prefix.rfind(L"\\\\", 0) == 0 ||
        prefix.rfind(L"file:///", 0) == 0)
    {
        return true;
    }

    return false;
}

bool JsonKeyCarriesPath(std::string_view key)
{
    std::string lowered;
    lowered.reserve(key.size());
    for (char character : key)
    {
        lowered.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
    }

    return lowered.find("path") != std::string::npos ||
           lowered.find("root") != std::string::npos ||
           lowered.find("folder") != std::string::npos ||
           lowered.find("directory") != std::string::npos ||
           lowered.find("file") != std::string::npos;
}

std::wstring DisplayNameForPath(fs::path const& path, std::wstring_view fallback)
{
    return ::Stereo2Spatial::DisplayNameForPath(path, fallback);
}
} // namespace

namespace Stereo2Spatial::DiagnosticsDetail
{
void RedactPathsInJsonValue(
    nlohmann::json& value,
    std::string_view const keyHint)
{
    if (value.is_string())
    {
        auto const stringValue = ToWide(value.get_ref<std::string const&>());
        if (JsonKeyCarriesPath(keyHint) && LooksLikeAbsolutePathValue(stringValue))
        {
            value = "<redacted-path>";
            return;
        }

        value = ToUtf8(RedactAbsolutePaths(stringValue));
        return;
    }

    if (value.is_array())
    {
        for (auto& element : value)
        {
            RedactPathsInJsonValue(element, keyHint);
        }
        return;
    }

    if (value.is_object())
    {
        for (auto& entry : value.items())
        {
            RedactPathsInJsonValue(entry.value(), entry.key());
        }
    }
}

void CopySanitizedJsonLogForExport(
    fs::path const& sourcePath,
    fs::path const& destinationPath)
{
    std::ifstream input(sourcePath, std::ios::binary);
    if (!input.is_open())
    {
        throw std::runtime_error("Failed to open a diagnostics log for export.");
    }

    std::ofstream output(destinationPath, std::ios::binary | std::ios::trunc);
    if (!output.is_open())
    {
        throw std::runtime_error("Failed to create a sanitized diagnostics log for export.");
    }

    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        auto parsed = nlohmann::json::parse(line, nullptr, false);
        if (!parsed.is_discarded())
        {
            RedactPathsInJsonValue(parsed);
            auto const serialized = parsed.dump();
            output.write(serialized.data(), static_cast<std::streamsize>(serialized.size()));
        }
        else
        {
            auto const sanitized = ToUtf8(RedactAbsolutePaths(ToWide(line)));
            output.write(sanitized.data(), static_cast<std::streamsize>(sanitized.size()));
        }

        output.put('\n');
        if (!output.good())
        {
            throw std::runtime_error("Failed while writing a sanitized diagnostics log.");
        }
    }

    if (!input.eof() || input.bad())
    {
        throw std::runtime_error("Failed while reading a diagnostics log for export.");
    }
}

std::wstring SanitizeDiagnosticsTextForExport(std::wstring_view value)
{
    return RedactAbsolutePaths(value);
}

std::wstring SanitizeDiagnosticsTextForStorage(std::wstring_view value)
{
    return RedactAbsolutePaths(value);
}

std::wstring RedactedRootPath(fs::path const& rootPath)
{
    return DisplayNameForPath(rootPath, L"root");
}

std::wstring RedactedSourcePath(fs::path const& rootPath, fs::path const& sourcePath)
{
    auto const canonicalRoot = ::Stereo2Spatial::CanonicalizePathForComparison(rootPath);
    auto const canonicalSource = ::Stereo2Spatial::CanonicalizePathForComparison(sourcePath);
    if (!canonicalRoot.empty() &&
        !canonicalSource.empty() &&
        ::Stereo2Spatial::IsSameOrDescendantPath(canonicalSource, canonicalRoot))
    {
        auto const relativePath = canonicalSource.lexically_relative(canonicalRoot);
        if (!relativePath.empty())
        {
            return relativePath.native();
        }
    }

    return DisplayNameForPath(sourcePath, L"source");
}

fs::path MakeUniqueExportDirectory(fs::path const& exportRoot)
{
    auto const baseName = std::wstring(L"Stereo2Spatial-diagnostics-") + UtcTimestamp(true);
    auto candidate = exportRoot / baseName;
    if (!fs::exists(candidate))
    {
        return candidate;
    }

    for (int index = 2; index < 1000; ++index)
    {
        candidate = exportRoot / (baseName + L"-" + std::to_wstring(index));
        if (!fs::exists(candidate))
        {
            return candidate;
        }
    }

    throw std::runtime_error("Failed to allocate a unique diagnostics export folder.");
}

std::vector<fs::path> CopyMatchingFiles(
    fs::path const& sourceRoot,
    fs::path const& destinationRoot,
    std::wstring_view extension)
{
    std::vector<fs::path> copiedFiles;
    std::error_code error;

    if (!fs::exists(sourceRoot, error) || error)
    {
        return copiedFiles;
    }

    fs::create_directories(destinationRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to create diagnostics export directory.");
    }

    for (auto const& entry : fs::directory_iterator(sourceRoot, fs::directory_options::skip_permission_denied, error))
    {
        if (error)
        {
            throw std::runtime_error("Failed while enumerating diagnostics files.");
        }

        if (!entry.is_regular_file())
        {
            continue;
        }

        auto const sourcePath = entry.path();
        if (_wcsicmp(sourcePath.extension().c_str(), extension.data()) != 0)
        {
            continue;
        }

        auto const destinationPath = destinationRoot / sourcePath.filename();
        if (_wcsicmp(sourcePath.extension().c_str(), L".jsonl") == 0)
        {
            CopySanitizedJsonLogForExport(sourcePath, destinationPath);
        }
        else
        {
            std::error_code copyError;
            fs::copy_file(sourcePath, destinationPath, fs::copy_options::overwrite_existing, copyError);
            if (copyError)
            {
                throw std::runtime_error("Failed to copy a diagnostics file into the export package.");
            }
        }

        copiedFiles.push_back(destinationPath.filename());
    }

    return copiedFiles;
}

std::optional<fs::path> WriteLibraryScanFailuresReport(
    fs::path const& packagePath,
    std::wstring_view stateRootPath)
{
    auto const failures = ::Stereo2Spatial::LoadLibraryScanFailures(stateRootPath);
    if (failures.empty())
    {
        return std::nullopt;
    }

    auto const reportPath = packagePath / L"library_scan_failures.json";
    std::ofstream reportStream(reportPath, std::ios::binary | std::ios::trunc);
    if (!reportStream.is_open())
    {
        throw std::runtime_error("Failed to create the library scan failure report.");
    }

    std::ostringstream stream;
    stream << "{\n"
           << "  \"count\": " << failures.size() << ",\n"
           << "  \"paths_redacted\": true,\n"
           << "  \"failures\": [\n";
    for (size_t index = 0; index < failures.size(); ++index)
    {
        auto const& failure = failures[index];
        stream << "    {\n"
               << "      \"root_path\": " << JsonQuoted(RedactedRootPath(fs::path(failure.rootPath))) << ",\n"
               << "      \"source_path\": " << JsonQuoted(RedactedSourcePath(fs::path(failure.rootPath), fs::path(failure.sourcePath))) << ",\n"
               << "      \"error_text\": " << JsonQuoted(SanitizeDiagnosticsTextForExport(failure.errorText)) << ",\n"
               << "      \"updated_at_ms\": " << failure.updatedAtMs << "\n"
               << "    }";
        if (index + 1 < failures.size())
        {
            stream << ',';
        }
        stream << '\n';
    }
    stream << "  ]\n"
           << "}\n";

    auto const report = stream.str();
    reportStream.write(report.data(), static_cast<std::streamsize>(report.size()));
    if (!reportStream.good())
    {
        throw std::runtime_error("Failed while writing the library scan failure report.");
    }

    return reportPath.filename();
}

std::string BuildExportManifest(
    DiagnosticsRuntime const& runtime,
    fs::path const& packagePath,
    std::vector<fs::path> const& copiedLogs,
    std::vector<fs::path> const& copiedDumps,
    std::optional<fs::path> const& libraryScanFailuresReport)
{
    (void)packagePath;
    std::ostringstream stream;
    stream << "{\n"
           << "  \"exported_at_utc\": " << JsonQuoted(UtcTimestamp(false)) << ",\n"
           << "  \"package_version\": " << JsonQuoted(runtime.packageVersion) << ",\n"
           << "  \"package_identity_present\": " << (runtime.packageFullName.empty() || runtime.packageFullName == L"unavailable" ? "false" : "true") << ",\n"
           << "  \"session_id\": " << JsonQuoted(runtime.sessionId) << ",\n"
           << "  \"etw_provider\": " << JsonQuoted(kDiagnosticsEtwProviderName) << ",\n"
           << "  \"startup_tracing_enabled\": " << (StartupTracingEnabled() ? "true" : "false") << ",\n"
           << "  \"crash_dump_collection_enabled\": " << (CrashDumpCollectionEnabled() ? "true" : "false") << ",\n"
           << "  \"paths_redacted\": true,\n"
           << "  \"active_session_log\": " << JsonQuoted(runtime.activeLogPath.filename().native()) << ",\n"
           << "  \"logs\": [";

    for (size_t index = 0; index < copiedLogs.size(); ++index)
    {
        if (index > 0)
        {
            stream << ", ";
        }
        stream << JsonQuoted(copiedLogs[index].native());
    }

    stream << "],\n"
           << "  \"dumps\": [";

    for (size_t index = 0; index < copiedDumps.size(); ++index)
    {
        if (index > 0)
        {
            stream << ", ";
        }
        stream << JsonQuoted(copiedDumps[index].native());
    }

    stream << "],\n"
           << "  \"library_scan_failures\": ";
    if (libraryScanFailuresReport.has_value())
    {
        stream << JsonQuoted(libraryScanFailuresReport->native());
    }
    else
    {
        stream << "null";
    }

    stream << "\n"
           << "}\n";
    return stream.str();
}
} // namespace Stereo2Spatial::DiagnosticsDetail

namespace Stereo2Spatial
{
DiagnosticsExportResult ExportDiagnosticsPackage(std::filesystem::path const& exportRoot)
{
    DiagnosticsDetail::EnsureInitialized();

    DiagnosticsDetail::DiagnosticsRuntime runtimeSnapshot;
    {
        auto& runtime = DiagnosticsDetail::Runtime();
        std::lock_guard const lock(runtime.mutex);
        runtimeSnapshot.sessionId = runtime.sessionId;
        runtimeSnapshot.processImageName = runtime.processImageName;
        runtimeSnapshot.packageVersion = runtime.packageVersion;
        runtimeSnapshot.packageFullName = runtime.packageFullName;
        runtimeSnapshot.processImagePath = runtime.processImagePath;
        runtimeSnapshot.logsRoot = runtime.logsRoot;
        runtimeSnapshot.dumpsRoot = runtime.dumpsRoot;
        runtimeSnapshot.activeLogPath = runtime.activeLogPath;
    }

    std::error_code error;
    std::filesystem::create_directories(exportRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to initialize the diagnostics export destination.");
    }

    auto const packagePath = DiagnosticsDetail::MakeUniqueExportDirectory(exportRoot);
    auto const logsDestination = packagePath / L"logs";
    auto const dumpsDestination = packagePath / L"dumps";
    std::filesystem::create_directories(packagePath, error);
    if (error)
    {
        throw std::runtime_error("Failed to create the diagnostics export package root.");
    }

    auto const copiedLogs = DiagnosticsDetail::CopyMatchingFiles(runtimeSnapshot.logsRoot, logsDestination, L".jsonl");
    auto const copiedDumps = DiagnosticsDetail::CopyMatchingFiles(runtimeSnapshot.dumpsRoot, dumpsDestination, L".dmp");
    auto const libraryScanFailuresReport = DiagnosticsDetail::WriteLibraryScanFailuresReport(
        packagePath,
        DiagnosticsDetail::ResolveStateRootPath());

    auto const manifestPath = packagePath / L"manifest.json";
    std::ofstream manifestStream(manifestPath, std::ios::binary | std::ios::trunc);
    if (!manifestStream.is_open())
    {
        throw std::runtime_error("Failed to create the diagnostics export manifest.");
    }

    auto const manifest = DiagnosticsDetail::BuildExportManifest(
        runtimeSnapshot,
        packagePath,
        copiedLogs,
        copiedDumps,
        libraryScanFailuresReport);
    manifestStream.write(manifest.data(), static_cast<std::streamsize>(manifest.size()));
    if (!manifestStream.good())
    {
        throw std::runtime_error("Failed while writing the diagnostics export manifest.");
    }

    auto const readmePath = packagePath / L"README.txt";
    std::ofstream readmeStream(readmePath, std::ios::binary | std::ios::trunc);
    if (!readmeStream.is_open())
    {
        throw std::runtime_error("Failed to create the diagnostics export README.");
    }

    auto const readme =
        "Stereo2Spatial diagnostics package\r\n"
        "=================================\r\n"
        "\r\n"
        "Included by default:\r\n"
        "- Structured local session logs\r\n"
        "- Local crash dumps when present\r\n"
        "- Export manifest with package/session metadata\r\n"
        "- Library scan failures report when indexing issues exist\r\n"
        "- Absolute local filesystem paths redacted by default\r\n"
        "\r\n"
        "Not included:\r\n"
        "- Source audio files\r\n"
        "- Generated audio artifacts\r\n"
        "- Downloaded model bundles\r\n"
        "\r\n"
        "ETW provider name:\r\n"
        "- Stereo2Spatial.Diagnostics\r\n";
    readmeStream.write(readme, static_cast<std::streamsize>(strlen(readme)));
    if (!readmeStream.good())
    {
        throw std::runtime_error("Failed while writing the diagnostics export README.");
    }

    DiagnosticsExportResult result;
    result.packagePath = packagePath;
    result.logFileCount = copiedLogs.size();
    result.dumpFileCount = copiedDumps.size();
    return result;
}
} // namespace Stereo2Spatial
