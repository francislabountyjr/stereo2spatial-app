#include "TestSupport.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Infrastructure/PathSecurity.h"
#include "LibraryStateDatabase.h"
#include "LaunchOverrides.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include <winrt/base.h>
#include <winsqlite/winsqlite3.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
::Stereo2Spatial::LaunchOverrides g_testLaunchOverrides;
using RawDbHandle = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

std::string ReadUtf8File(fs::path const& path)
{
    std::ifstream stream(path, std::ios::binary);
    return std::string(
        std::istreambuf_iterator<char>(stream),
        std::istreambuf_iterator<char>());
}

class ScopedLaunchOverrides
{
  public:
    explicit ScopedLaunchOverrides(::Stereo2Spatial::LaunchOverrides const& overrides)
        : m_previous(::Stereo2Spatial::GetLaunchOverrides())
    {
        ::Stereo2Spatial::SetLaunchOverrides(overrides);
    }

    ~ScopedLaunchOverrides()
    {
        ::Stereo2Spatial::SetLaunchOverrides(m_previous);
    }

  private:
    ::Stereo2Spatial::LaunchOverrides m_previous;
};

void ExecuteRawSql(sqlite3* db, char const* sql)
{
    char* errorMessage = nullptr;
    auto const result = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);
    if (result != SQLITE_OK)
    {
        std::string message = errorMessage != nullptr ? errorMessage : "SQLite execution failed.";
        sqlite3_free(errorMessage);
        throw std::runtime_error(message);
    }
}

RawDbHandle OpenRawDatabase(fs::path const& stateRoot)
{
    sqlite3* rawDb = nullptr;
    auto const path = stateRoot / L"library.sqlite3";
    auto const utf8Path = winrt::to_string(winrt::hstring(path.native()));
    auto const openResult = sqlite3_open_v2(
        utf8Path.c_str(),
        &rawDb,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr);
    RawDbHandle db(rawDb, sqlite3_close);
    if (openResult != SQLITE_OK || !db)
    {
        auto const message = rawDb != nullptr ? sqlite3_errmsg(rawDb) : "Failed to open SQLite database.";
        throw std::runtime_error(message);
    }

    sqlite3_extended_result_codes(db.get(), 1);
    return db;
}
} // namespace

namespace Stereo2Spatial
{
void SetLaunchOverrides(LaunchOverrides const& overrides)
{
    g_testLaunchOverrides = overrides;
}

LaunchOverrides GetLaunchOverrides()
{
    return g_testLaunchOverrides;
}
} // namespace Stereo2Spatial

namespace Stereo2Spatial::Tests
{
TEST_CLASS(DiagnosticsServiceTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExportDiagnosticsPackageProducesManifestReadmeAndLogs)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(DiagnosticsSettingStorageKeyHonorsSettingsNamespace)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(DiagnosticsStartupTracingDefaultsToDisabledAndPersistedLogsRedactPaths)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExportDiagnosticsPackageSucceedsWhenLogsAndFailureInputsAreMissing)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExportDiagnosticsPackageRejectsInvalidExportRoot)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(DiagnosticsCrashDumpCollectionIsUnsupportedWithoutPackageIdentity)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(SharedPathHelpersNormalizeComparisonsAndDisplayNames)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ExportDiagnosticsPackageProducesManifestReadmeAndLogs){
                                                                                                TemporaryDirectory temp(L"diagnostics_export");
auto const diagnosticsRoot = temp.Path() / L"diagnostics-root";
auto const exportRoot = temp.Path() / L"exports";
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";
ScopedEnvironmentVariable diagnosticsRootOverride(
    L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
    diagnosticsRoot.wstring());
auto overrides = ::Stereo2Spatial::LaunchOverrides{};
overrides.stateRootPath = stateRoot.wstring();
ScopedLaunchOverrides const scopedOverrides(overrides);

Stereo2Spatial::Tests::EnsureFile(musicRoot / L"Album" / L"broken.wav", "probe-fail");
EnsureLibraryStateDatabase(stateRoot.wstring());
AddLibraryRoot(stateRoot.wstring(), musicRoot.wstring());
auto db = OpenRawDatabase(stateRoot);
ExecuteRawSql(
    db.get(),
    "UPDATE library_scan_failures "
    "SET error_text = 'Failed to probe C:\\\\Users\\\\Private\\\\absolute-secret.wav while scanning the library.';");

ShutdownDiagnostics();
InitializeDiagnostics();
LogDiagnosticsInfo(
    L"tests.diagnostics",
    L"Diagnostics export verification.",
    L"unit-test");
LogDiagnosticsInfo(
    L"tests.diagnostics_redaction",
    L"Diagnostics export path redaction verification.",
    L"path=" + (temp.Path() / L"absolute-private-token" / L"nested" / L"secret.wav").native());

auto const logsPath = fs::path(DiagnosticsLogsPath());
auto const sessionLogPath = fs::path(DiagnosticsSessionLogPath());
auto const dumpPath = fs::path(DiagnosticsDumpPath());

Assert::IsTrue(logsPath == diagnosticsRoot / L"logs");
Assert::IsTrue(sessionLogPath.parent_path() == diagnosticsRoot / L"logs");
Assert::IsTrue(dumpPath == diagnosticsRoot / L"logs" / L"dumps");
Assert::AreEqual(
    std::wstring(L"Stereo2Spatial.Diagnostics").c_str(),
    DiagnosticsEtwProviderName().c_str());

{
    std::ofstream sessionLog(sessionLogPath, std::ios::binary | std::ios::app);
    Assert::IsTrue(static_cast<bool>(sessionLog));
    sessionLog << "{\"candidate_path\":\"\\\\\\\\?\\\\C:\\\\Users\\\\Private\\\\extended-secret.wav\","
                  "\"download_uri\":\"file:///C:/Users/Private/uri-secret.wav\","
                  "\"note\":\"keep\"}\n";
    sessionLog << "Malformed diagnostics line with C:\\Users\\Private\\raw-secret.wav that should still be redacted.\n";
}

auto const exportResult = ExportDiagnosticsPackage(exportRoot);
ShutdownDiagnostics();

Assert::IsTrue(fs::exists(exportResult.packagePath));
Assert::IsTrue(exportResult.logFileCount >= 1);
Assert::IsTrue(fs::exists(exportResult.packagePath / L"README.txt"));
Assert::IsTrue(fs::exists(exportResult.packagePath / L"manifest.json"));
Assert::IsTrue(fs::exists(exportResult.packagePath / L"library_scan_failures.json"));

auto const exportedLogsRoot = exportResult.packagePath / L"logs";
Assert::IsTrue(fs::exists(exportedLogsRoot));
Assert::IsTrue(fs::exists(exportedLogsRoot / sessionLogPath.filename()));
auto const exportedLogText = ReadUtf8File(exportedLogsRoot / sessionLogPath.filename());
Assert::IsTrue(exportedLogText.find("absolute-private-token") == std::string::npos);
Assert::IsTrue(exportedLogText.find("extended-secret.wav") == std::string::npos);
Assert::IsTrue(exportedLogText.find("uri-secret.wav") == std::string::npos);
Assert::IsTrue(exportedLogText.find("raw-secret.wav") == std::string::npos);
Assert::IsTrue(exportedLogText.find("<redacted-path>") != std::string::npos);
Assert::IsTrue(exportedLogText.find("\"candidate_path\":\"<redacted-path>\"") != std::string::npos);
Assert::IsTrue(exportedLogText.find("\"download_uri\":\"<redacted-path>\"") != std::string::npos);
Assert::IsTrue(exportedLogText.find("\"note\":\"keep\"") != std::string::npos);

auto const manifestText = ReadUtf8File(exportResult.packagePath / L"manifest.json");
Assert::IsTrue(manifestText.find("\"etw_provider\": \"Stereo2Spatial.Diagnostics\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"logs\": [") != std::string::npos);
Assert::IsTrue(manifestText.find("\"crash_dump_collection_enabled\": false") != std::string::npos);
Assert::IsTrue(manifestText.find("\"library_scan_failures\": \"library_scan_failures.json\"") != std::string::npos);
Assert::IsTrue(manifestText.find("\"paths_redacted\": true") != std::string::npos);
Assert::IsTrue(manifestText.find("\"package_full_name\":") == std::string::npos);
Assert::IsTrue(manifestText.find("\"export_path\":") == std::string::npos);

auto const failureReportText = ReadUtf8File(exportResult.packagePath / L"library_scan_failures.json");
Assert::IsTrue(failureReportText.find("\"count\": 1") != std::string::npos);
Assert::IsTrue(failureReportText.find("\"error_text\": ") != std::string::npos);
Assert::IsTrue(failureReportText.find("<redacted-path>") != std::string::npos);
Assert::IsTrue(failureReportText.find("\"paths_redacted\"") != std::string::npos);
Assert::IsTrue(failureReportText.find("\"root_path\": \"music\"") != std::string::npos);
Assert::IsTrue(failureReportText.find("\"source_path\": \"Album\\\\broken.wav\"") != std::string::npos);
Assert::IsTrue(failureReportText.find("absolute-secret.wav") == std::string::npos);
Assert::IsTrue(failureReportText.find("C:\\\\Users\\\\Private") == std::string::npos);

auto const readmeText = ReadUtf8File(exportResult.packagePath / L"README.txt");
Assert::IsTrue(readmeText.find("Stereo2Spatial diagnostics package") != std::string::npos);
Assert::IsTrue(readmeText.find("Library scan failures report") != std::string::npos);
Assert::IsTrue(readmeText.find("Absolute local filesystem paths redacted by default") != std::string::npos);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(DiagnosticsSettingStorageKeyHonorsSettingsNamespace)
{
    auto overrides = ::Stereo2Spatial::LaunchOverrides{};
    overrides.settingsNamespace = L"diagnostics_tests: ";
    ScopedLaunchOverrides const scopedOverrides(overrides);
    Assert::AreEqual(
        std::wstring(L"diagnostics_tests.collect_startup_traces").c_str(),
        DiagnosticsSettingStorageKey(L"collect_startup_traces").c_str());
    Assert::AreEqual(
        std::wstring(L"diagnostics_tests.collect_crash_dumps").c_str(),
        DiagnosticsSettingStorageKey(L"collect_crash_dumps").c_str());

    Assert::IsFalse(DiagnosticsCrashDumpsEnabled());

    ::Stereo2Spatial::SetLaunchOverrides({});
    Assert::AreEqual(
        std::wstring(L"collect_startup_traces").c_str(),
        DiagnosticsSettingStorageKey(L"collect_startup_traces").c_str());
    Assert::IsFalse(DiagnosticsCrashDumpsEnabled());
}

TEST_METHOD(DiagnosticsStartupTracingDefaultsToDisabledAndPersistedLogsRedactPaths)
{
    TemporaryDirectory temp(L"diagnostics_write_redaction");
    auto const diagnosticsRoot = temp.Path() / L"diagnostics-root";
    ScopedEnvironmentVariable diagnosticsRootOverride(
        L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
        diagnosticsRoot.wstring());

    auto overrides = ::Stereo2Spatial::LaunchOverrides{};
    overrides.settingsNamespace = L"diagnostics_write_redaction";
    ScopedLaunchOverrides const scopedOverrides(overrides);

    Assert::IsFalse(DiagnosticsStartupTracingEnabled());

    ShutdownDiagnostics();
    InitializeDiagnostics();
    auto const sessionLogPath = fs::path(DiagnosticsSessionLogPath());
    LogDiagnosticsInfo(
        L"tests.write_redaction",
        L"Path write redaction verification.",
        L"state_root=C:\\Users\\Private\\Stereo2Spatial; export=file:///C:/Users/Private/export.zip");
    ShutdownDiagnostics();

    auto const sessionLogText = ReadUtf8File(sessionLogPath);
    Assert::IsTrue(sessionLogText.find("C:\\\\Users\\\\Private") == std::string::npos);
    Assert::IsTrue(sessionLogText.find("file:///C:/Users/Private/export.zip") == std::string::npos);
    Assert::IsTrue(sessionLogText.find("<redacted-path>") != std::string::npos);
}

TEST_METHOD(ExportDiagnosticsPackageSucceedsWhenLogsAndFailureInputsAreMissing)
{
    TemporaryDirectory temp(L"diagnostics_missing_inputs");
    auto const diagnosticsRoot = temp.Path() / L"diagnostics-root";
    auto const exportRoot = temp.Path() / L"exports";
    auto const stateRoot = temp.Path() / L"state";
    ScopedEnvironmentVariable diagnosticsRootOverride(
        L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
        diagnosticsRoot.wstring());

    auto overrides = ::Stereo2Spatial::LaunchOverrides{};
    overrides.stateRootPath = stateRoot.wstring();
    ScopedLaunchOverrides const scopedOverrides(overrides);

    ShutdownDiagnostics();
    InitializeDiagnostics();
    auto const logsPath = fs::path(DiagnosticsLogsPath());
    Assert::IsTrue(fs::exists(logsPath));

    std::error_code removeError;
    fs::remove_all(logsPath, removeError);
    Assert::IsTrue(!removeError);

    auto const exportResult = ExportDiagnosticsPackage(exportRoot);
    ShutdownDiagnostics();

    Assert::IsTrue(fs::exists(exportResult.packagePath));
    Assert::AreEqual(size_t{0}, exportResult.logFileCount);
    Assert::AreEqual(size_t{0}, exportResult.dumpFileCount);
    Assert::IsTrue(fs::exists(exportResult.packagePath / L"README.txt"));
    Assert::IsTrue(fs::exists(exportResult.packagePath / L"manifest.json"));
    Assert::IsFalse(fs::exists(exportResult.packagePath / L"logs"));
    Assert::IsFalse(fs::exists(exportResult.packagePath / L"dumps"));
    Assert::IsFalse(fs::exists(exportResult.packagePath / L"library_scan_failures.json"));

    auto const manifestText = ReadUtf8File(exportResult.packagePath / L"manifest.json");
    Assert::IsTrue(manifestText.find("\"logs\": []") != std::string::npos);
    Assert::IsTrue(manifestText.find("\"dumps\": []") != std::string::npos);
    Assert::IsTrue(manifestText.find("\"library_scan_failures\": null") != std::string::npos);
}

TEST_METHOD(ExportDiagnosticsPackageRejectsInvalidExportRoot)
{
    TemporaryDirectory temp(L"diagnostics_invalid_export_root");
    auto const diagnosticsRoot = temp.Path() / L"diagnostics-root";
    auto const invalidExportRoot = temp.Path() / L"occupied.txt";
    ScopedEnvironmentVariable diagnosticsRootOverride(
        L"STEREO2SPATIAL_DIAGNOSTICS_ROOT",
        diagnosticsRoot.wstring());
    EnsureFile(invalidExportRoot, "occupied");

    ShutdownDiagnostics();
    InitializeDiagnostics();

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const exportResult = ExportDiagnosticsPackage(invalidExportRoot);
                (void)exportResult; });

    ShutdownDiagnostics();
}

TEST_METHOD(DiagnosticsCrashDumpCollectionIsUnsupportedWithoutPackageIdentity)
{
    Assert::IsFalse(DiagnosticsCrashDumpCollectionSupported());
    Assert::IsFalse(DiagnosticsCrashDumpsEnabled());
}

TEST_METHOD(SharedPathHelpersNormalizeComparisonsAndDisplayNames)
{
    Assert::IsTrue(
        ::Stereo2Spatial::PathTokensEqual(
            L"C:/Users/Test/Music/Track.wav",
            L"c:\\users\\test\\music\\track.wav"));
    Assert::IsTrue(
        ::Stereo2Spatial::PathTokenEndsWith(
            LR"(\\server\share\Album\Track.wav)",
            L"album/track.wav"));
    Assert::AreEqual(
        std::wstring(L"Track.wav").c_str(),
        ::Stereo2Spatial::DisplayNameForPath(
            fs::path(LR"(C:\Users\Test\Music\Track.wav)"),
            L"fallback")
            .c_str());
    Assert::AreEqual(
        std::wstring(L"Music").c_str(),
        ::Stereo2Spatial::DisplayNameForPath(
            fs::path(LR"(C:\Users\Test\Music\)"),
            L"fallback")
            .c_str());
    Assert::AreEqual(
        std::wstring(L"fallback").c_str(),
        ::Stereo2Spatial::DisplayNameForPath(
            fs::path(LR"(C:\)"),
            L"fallback")
            .c_str());
}
}
;
}
