#include "DiagnosticsService.Internal.h"

#include <windows.h>

#include <wil/resource.h>

#pragma comment(lib, "advapi32.lib")

namespace
{
using namespace Stereo2Spatial::DiagnosticsDetail;

std::wstring LocalDumpsRegistryPath(DiagnosticsRuntime const& runtime)
{
    return L"Software\\Microsoft\\Windows\\Windows Error Reporting\\LocalDumps\\" +
           runtime.processImageName;
}

std::wstring ConfigureLocalDumpsLocked(DiagnosticsRuntime const& runtime)
{
    auto const registryPath = LocalDumpsRegistryPath(runtime);

    HKEY key = nullptr;
    auto const createResult = ::RegCreateKeyExW(
        HKEY_CURRENT_USER,
        registryPath.c_str(),
        0,
        nullptr,
        0,
        KEY_SET_VALUE,
        nullptr,
        &key,
        nullptr);
    if (createResult != ERROR_SUCCESS)
    {
        return L"RegCreateKeyExW failed with error " + std::to_wstring(createResult) + L".";
    }

    wil::unique_hkey keyHandle{key};

    auto const dumpFolder = runtime.dumpsRoot.native();
    auto const dumpFolderBytes =
        static_cast<DWORD>((dumpFolder.size() + 1) * sizeof(wchar_t));
    auto dumpCount = static_cast<DWORD>(5);
    auto dumpType = static_cast<DWORD>(1);

    auto const folderResult = ::RegSetValueExW(
        keyHandle.get(),
        L"DumpFolder",
        0,
        REG_EXPAND_SZ,
        reinterpret_cast<BYTE const*>(dumpFolder.c_str()),
        dumpFolderBytes);
    if (folderResult != ERROR_SUCCESS)
    {
        return L"Failed to set DumpFolder. RegSetValueExW returned " +
               std::to_wstring(folderResult) + L".";
    }

    auto const countResult = ::RegSetValueExW(
        keyHandle.get(),
        L"DumpCount",
        0,
        REG_DWORD,
        reinterpret_cast<BYTE const*>(&dumpCount),
        sizeof(dumpCount));
    if (countResult != ERROR_SUCCESS)
    {
        return L"Failed to set DumpCount. RegSetValueExW returned " +
               std::to_wstring(countResult) + L".";
    }

    auto const typeResult = ::RegSetValueExW(
        keyHandle.get(),
        L"DumpType",
        0,
        REG_DWORD,
        reinterpret_cast<BYTE const*>(&dumpType),
        sizeof(dumpType));
    if (typeResult != ERROR_SUCCESS)
    {
        return L"Failed to set DumpType. RegSetValueExW returned " +
               std::to_wstring(typeResult) + L".";
    }

    return {};
}

std::wstring ClearLocalDumpsLocked(DiagnosticsRuntime const& runtime)
{
    auto const registryPath = LocalDumpsRegistryPath(runtime);
    auto const deleteResult = ::RegDeleteTreeW(HKEY_CURRENT_USER, registryPath.c_str());
    if (deleteResult == ERROR_SUCCESS ||
        deleteResult == ERROR_FILE_NOT_FOUND ||
        deleteResult == ERROR_PATH_NOT_FOUND)
    {
        return {};
    }

    return L"RegDeleteTreeW failed with error " + std::to_wstring(deleteResult) + L".";
}
} // namespace

namespace Stereo2Spatial::DiagnosticsDetail
{
LocalDumpsPolicyResult ApplyLocalDumpsPolicyLocked(DiagnosticsRuntime const& runtime)
{
    LocalDumpsPolicyResult result;
    result.supported = CrashDumpCollectionSupported();
    if (!result.supported)
    {
        return result;
    }

    result.enabled = CrashDumpCollectionEnabled();
    result.errorText = result.enabled
                           ? ConfigureLocalDumpsLocked(runtime)
                           : ClearLocalDumpsLocked(runtime);
    return result;
}
} // namespace Stereo2Spatial::DiagnosticsDetail

namespace Stereo2Spatial
{
void RefreshDiagnosticsLocalDumpPolicy() noexcept
{
    try
    {
        DiagnosticsDetail::EnsureInitialized();

        auto& runtime = DiagnosticsDetail::Runtime();
        DiagnosticsDetail::LocalDumpsPolicyResult policy;
        {
            std::lock_guard const lock(runtime.mutex);
            if (!runtime.initialized)
            {
                return;
            }

            policy = DiagnosticsDetail::ApplyLocalDumpsPolicyLocked(runtime);
        }

        if (!policy.supported)
        {
            LogDiagnosticsInfo(
                L"diagnostics.local_dumps_setting",
                L"WER local dumps remain unsupported for this package channel.",
                L"redacted");
        }
        else if (policy.enabled && policy.errorText.empty())
        {
            LogDiagnosticsInfo(
                L"diagnostics.local_dumps_setting",
                L"WER local dumps enabled from diagnostics settings.",
                L"redacted");
        }
        else if (!policy.enabled && policy.errorText.empty())
        {
            LogDiagnosticsInfo(
                L"diagnostics.local_dumps_setting",
                L"WER local dumps disabled from diagnostics settings.",
                L"redacted");
        }
        else
        {
            LogDiagnosticsWarning(
                L"diagnostics.local_dumps_setting",
                policy.enabled
                    ? L"WER local dump enable failed from diagnostics settings."
                    : L"WER local dump disable failed from diagnostics settings.",
                policy.errorText);
        }
    }
    catch (...)
    {
    }
}
} // namespace Stereo2Spatial
