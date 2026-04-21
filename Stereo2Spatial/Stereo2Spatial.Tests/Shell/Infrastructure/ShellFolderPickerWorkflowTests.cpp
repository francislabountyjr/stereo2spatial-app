#include "Shell/Infrastructure/ShellFolderPickerWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellFolderPickerWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(FolderPickerContractsExposeStableUserMessaging)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(FolderPickerResultResolutionHandlesCancellationAndMissingPaths)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(FolderPickerContractsExposeStableUserMessaging){
                                    auto const libraryContract = BuildShellFolderPickerContract(
                                        ShellFolderPickerPurpose::LibraryImport);
Assert::AreEqual(
    L"Desktop window handle is not ready yet. The library picker cannot open.",
    libraryContract.unavailableSummary.c_str());
Assert::IsTrue(
    libraryContract.suggestedStartLocation ==
    winrt::Windows::Storage::Pickers::PickerLocationId::MusicLibrary);

auto const diagnosticsContract = BuildShellFolderPickerContract(
    ShellFolderPickerPurpose::DiagnosticsExport);
Assert::AreEqual(
    L"Diagnostics export was cancelled.",
    diagnosticsContract.cancelledSummary.c_str());
Assert::AreEqual(
    L"Couldn't open the diagnostics export picker.",
    diagnosticsContract.pickerFailureSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(FolderPickerResultResolutionHandlesCancellationAndMissingPaths)
{
    auto const contract = BuildShellFolderPickerContract(
        ShellFolderPickerPurpose::ModelImport);

    auto const cancelled = ResolveShellFolderPickerResult(contract, {}, true);
    Assert::IsTrue(cancelled.pickedPath.empty());
    Assert::AreEqual(L"Model import was cancelled.", cancelled.immediateSummary.c_str());

    auto const missingPath = ResolveShellFolderPickerResult(contract, {}, false);
    Assert::IsTrue(missingPath.pickedPath.empty());
    Assert::AreEqual(
        L"The selected model folder did not expose a filesystem path.",
        missingPath.immediateSummary.c_str());

    auto const selected = ResolveShellFolderPickerResult(
        contract,
        L"E:\\Models\\Stereo2Spatial",
        false);
    Assert::AreEqual(L"E:\\Models\\Stereo2Spatial", selected.pickedPath.c_str());
    Assert::IsTrue(selected.immediateSummary.empty());
}
}
;
}
