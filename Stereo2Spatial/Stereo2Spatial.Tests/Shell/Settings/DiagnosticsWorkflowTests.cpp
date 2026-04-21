#include "TestSupport.h"

#include "Diagnostics/DiagnosticsService.h"
#include "LibraryStateDatabase.h"
#include "LaunchOverrides.h"
#include "Shell/Settings/DiagnosticsWorkflow.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <fstream>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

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
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellDiagnosticsWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(OpenDiagnosticsFolderSummariesStayStable)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDiagnosticsExportLogsAndBuildsSummary)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(OpenDiagnosticsFolderSummariesStayStable){
                                    Assert::AreEqual(
                                        L"Opened the app storage folder.",
                                        ::Stereo2Spatial::BuildOpenDiagnosticsFolderSummary(
                                            ::Stereo2Spatial::ShellDiagnosticsFolderTarget::StateRoot,
                                            true)
                                            .c_str());
Assert::AreEqual(
    L"Windows did not open the diagnostics logs folder.",
    ::Stereo2Spatial::BuildOpenDiagnosticsFolderSummary(
        ::Stereo2Spatial::ShellDiagnosticsFolderTarget::LogsRoot,
        false)
        .c_str());
Assert::AreEqual(
    L"Couldn't open the diagnostics logs folder.",
    ::Stereo2Spatial::BuildOpenDiagnosticsFolderFailureSummary(
        ::Stereo2Spatial::ShellDiagnosticsFolderTarget::LogsRoot)
        .c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteDiagnosticsExportLogsAndBuildsSummary)
{
    TemporaryDirectory temp(L"shell_diagnostics_workflow_export");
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

    ShutdownDiagnostics();
    InitializeDiagnostics();
    LogDiagnosticsInfo(
        L"tests.shell_diagnostics_workflow",
        L"Diagnostics workflow export verification.");

    auto const sessionLogPath = fs::path(DiagnosticsSessionLogPath());
    auto const result = ::Stereo2Spatial::ExecuteDiagnosticsExport(exportRoot.wstring());
    auto const logText = ReadUtf8File(sessionLogPath);
    ShutdownDiagnostics();

    Assert::IsTrue(fs::exists(result.exportedPackagePath));
    Assert::IsTrue(result.exportedLogCount >= 1);
    Assert::AreEqual(
        ::Stereo2Spatial::BuildDiagnosticsExportSuccessSummary(
            result.exportedLogCount,
            result.exportedDumpCount)
            .c_str(),
        (L"Exported diagnostics package with " +
         std::to_wstring(result.exportedLogCount) +
         L" log file(s) and " +
         std::to_wstring(result.exportedDumpCount) +
         L" dump file(s).")
            .c_str());
    Assert::IsTrue(logText.find("\"event\":\"diagnostics.export_requested\"") != std::string::npos);
    Assert::IsTrue(logText.find("\"event\":\"diagnostics.exported\"") != std::string::npos);
}
}
;
}
