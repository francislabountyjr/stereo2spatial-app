#include "pch.h"

#include "Shell/Generation/GenerationAssets.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <stdexcept>

#include <winrt/Windows.ApplicationModel.h>

using namespace ::Stereo2Spatial::Detail::ShellGenerationAssets;

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial
{
fs::path BundledHrtfAssetRoot(fs::path const& installedRoot)
{
    return (installedRoot / L"BundledHrtf" / fs::path{kBundledHrtfFolderName}).lexically_normal();
}

bool IsValidHrtfAssetRoot(fs::path const& assetRoot)
{
    std::error_code error;
    return fs::exists(assetRoot / fs::path{kHrtfMetadataFileName}, error) &&
           !error &&
           fs::exists(assetRoot / fs::path{kHrtfBankFileName}, error) &&
           !error;
}

std::wstring BuildSelectedHrtfSummary(std::wstring_view selectedHrtfPath)
{
    if (selectedHrtfPath.empty())
    {
        return L"Binaural off";
    }

    std::error_code error;
    auto const assetPath = fs::path(selectedHrtfPath);
    auto const displayName = DisplayNameForPath(assetPath, L"HRTF");

    if (fs::exists(assetPath, error) && !error)
    {
        if (!IsValidHrtfAssetRoot(assetPath))
        {
            return L"HRTF folder invalid";
        }

        if (displayName == kBundledHrtfFolderName)
        {
            return L"Included HRTF";
        }

        return L"HRTF: " + displayName;
    }

    return L"HRTF folder missing";
}

ShellDefaultHrtfSelectionResult EnsureBundledDefaultHrtfSelection(
    std::wstring_view const currentSelectedHrtfPath,
    fs::path const& installedRoot,
    std::function<void(std::wstring_view)> const& persistSelection)
{
    ShellDefaultHrtfSelectionResult result;
    result.selectedHrtfPath = std::wstring(currentSelectedHrtfPath);

    try
    {
        if (!result.selectedHrtfPath.empty() &&
            IsValidHrtfAssetRoot(fs::path(result.selectedHrtfPath)))
        {
            return result;
        }

        auto const bundledRoot = BundledHrtfAssetRoot(installedRoot);
        if (!IsValidHrtfAssetRoot(bundledRoot))
        {
            LogDiagnosticsWarning(
                L"shell.hrtf.default_missing",
                L"Bundled default HRTF asset is missing or invalid.",
                L"source_root=" + bundledRoot.native());
            return result;
        }

        result.selectedHrtfPath = bundledRoot.native();
        if (persistSelection)
        {
            persistSelection(result.selectedHrtfPath);
        }
        result.changed = true;
        LogDiagnosticsInfo(
            L"shell.hrtf.default_selected",
            L"Selected the packaged bundled HRTF as the default asset.",
            L"path=" + result.selectedHrtfPath);
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"shell.hrtf.default_selection_failed",
            L"Failed to select the packaged bundled HRTF asset.",
            error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"shell.hrtf.default_selection_failed",
            L"Failed to select the packaged bundled HRTF asset.");
    }

    return result;
}

ShellDefaultHrtfSelectionResult EnsureBundledDefaultHrtfSelection(
    std::wstring_view const currentSelectedHrtfPath,
    std::function<void(std::wstring_view)> const& persistSelection)
{
    auto const installedRoot = std::wstring(
        winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path());
    return EnsureBundledDefaultHrtfSelection(
        currentSelectedHrtfPath,
        fs::path(installedRoot),
        persistSelection);
}

ShellLocalModelImportResult ImportLocalModelBundle(fs::path const& sourceFolder)
{
    auto const normalizedSourceFolder = sourceFolder.lexically_normal();
    ThrowIfPathIsNotDirectory(normalizedSourceFolder, "The selected model folder is no longer available.");

    auto const validation = ValidateModelBundle(normalizedSourceFolder);
    if (!validation.isValid)
    {
        throw std::runtime_error(winrt::to_string(winrt::hstring(validation.summary)));
    }

    ShellLocalModelImportResult result;
    result.selectedModelPath = validation.canonicalBundlePath.empty()
                                   ? normalizedSourceFolder.native()
                                   : validation.canonicalBundlePath;
    result.displayName = DisplayNameForPath(normalizedSourceFolder, L"model-bundle");
    return result;
}

ShellImportedHrtfResult ImportHrtfFolder(
    fs::path const& sourceFolder,
    fs::path const& targetRoot)
{
    auto const normalizedSourceFolder = sourceFolder.lexically_normal();
    ThrowIfPathIsNotDirectory(normalizedSourceFolder, "The selected HRTF folder is no longer available.");
    ValidateImportableHrtfFolder(normalizedSourceFolder);

    std::error_code error;
    fs::create_directories(targetRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to initialize the HRTF assets folder.");
    }

    ShellImportedHrtfResult result;
    fs::path destinationFolder = normalizedSourceFolder;
    if (!IsWithinRoot(normalizedSourceFolder, targetRoot))
    {
        destinationFolder = MakeUniqueDirectoryDestination(targetRoot, normalizedSourceFolder.filename());
        auto const stagingFolder = MakeUniqueStagingDirectoryDestination(targetRoot, destinationFolder);
        try
        {
            fs::create_directories(stagingFolder, error);
            if (error)
            {
                throw std::runtime_error("Failed to initialize the imported HRTF staging folder.");
            }

            error.clear();
            fs::copy_file(
                normalizedSourceFolder / fs::path{kHrtfMetadataFileName},
                stagingFolder / fs::path{kHrtfMetadataFileName},
                fs::copy_options::overwrite_existing,
                error);
            if (error)
            {
                throw std::runtime_error("Failed to copy the HRTF metadata asset.");
            }

            error.clear();
            fs::copy_file(
                normalizedSourceFolder / fs::path{kHrtfBankFileName},
                stagingFolder / fs::path{kHrtfBankFileName},
                fs::copy_options::overwrite_existing,
                error);
            if (error)
            {
                throw std::runtime_error("Failed to copy the HRTF bank asset.");
            }

            ValidateImportableHrtfFolder(stagingFolder);

            error.clear();
            fs::rename(stagingFolder, destinationFolder, error);
            if (error)
            {
                throw std::runtime_error("Failed to finalize the imported HRTF folder.");
            }
        }
        catch (...)
        {
            std::error_code cleanupError;
            fs::remove_all(stagingFolder, cleanupError);
            throw;
        }

        result.copiedIntoManagedRoot = true;
    }

    result.importedHrtfPath = destinationFolder.lexically_normal().native();
    result.displayName = DisplayNameForPath(normalizedSourceFolder, L"HRTF");
    return result;
}

ShellLocalModelImportExecutionResult ExecuteLocalModelImport(fs::path const& sourceFolder)
{
    ShellLocalModelImportExecutionResult result;
    try
    {
        auto const importedModel = ImportLocalModelBundle(sourceFolder);
        result.selectedModelPath = importedModel.selectedModelPath;
        result.displayName = importedModel.displayName;
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"model.import",
            L"Selecting a local model failed.",
            error);
        result.errorSummary = L"Couldn't add the model: " + ToWideMessage(error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"model.import",
            L"Selecting a local model failed.");
        result.errorSummary = L"Couldn't add the model.";
    }

    return result;
}

ShellImportedHrtfExecutionResult ExecuteHrtfImport(
    fs::path const& sourceFolder,
    fs::path const& targetRoot)
{
    ShellImportedHrtfExecutionResult result;
    try
    {
        auto const importedHrtf = ImportHrtfFolder(sourceFolder, targetRoot);
        result.importedHrtfPath = importedHrtf.importedHrtfPath;
        result.displayName = importedHrtf.displayName;
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"hrtf.import",
            L"Importing an HRTF folder failed.",
            error);
        result.errorSummary = L"Couldn't add the HRTF folder.";
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"hrtf.import",
            L"Importing an HRTF folder failed.");
        result.errorSummary = L"Couldn't add the HRTF folder.";
    }

    return result;
}

ShellModelResidencyExecutionResult ExecuteModelResidencyTransition(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel,
    bool const preferGpuEnabled,
    std::function<void(fs::path const&, std::string const&)> const& loadExecutor,
    std::function<void()> const& unloadExecutor)
{
    ShellModelResidencyExecutionResult result;
    auto const selectedModelLoaded = !state.selectedModelPath.empty() &&
                                     PathTokensEqual(state.selectedModelPath, state.loadedRuntimeModelPath);
    if (!selectedModelLoaded && (!selectedModel || !IsValidatedModelBundleStatus(selectedModel->status)))
    {
        result.errorSummary = L"Select a validated model bundle before loading it.";
        return result;
    }

    auto const modelPath = state.selectedModelPath;
    auto const modelTitle = selectedModel ? selectedModel->title : std::wstring{};
    auto const preferredDevice = GenerationDevicePreference(preferGpuEnabled);
    if ((selectedModelLoaded && !unloadExecutor) ||
        (!selectedModelLoaded && !loadExecutor))
    {
        result.errorSummary = L"Couldn't update model residency.";
        return result;
    }

    LogDiagnosticsInfo(
        selectedModelLoaded ? L"model.unload_requested" : L"model.load_requested",
        selectedModelLoaded ? L"Unload requested for the selected model." : L"Load requested for the selected model.",
        L"title=" + modelTitle + L"; path=" + modelPath);

    try
    {
        if (selectedModelLoaded)
        {
            unloadExecutor();
            result.successSummary = L"Unloaded model.";
        }
        else
        {
            auto const validation = ValidateModelBundle(fs::path(modelPath));
            if (!validation.isValid)
            {
                result.errorSummary = L"Couldn't update model residency: " + validation.summary;
                return result;
            }

            auto const validatedModelPath = validation.canonicalBundlePath.empty()
                                                ? modelPath
                                                : validation.canonicalBundlePath;
            loadExecutor(fs::path(validatedModelPath), preferredDevice);
            result.successSummary = modelTitle.empty()
                                        ? std::wstring{L"Loaded model."}
                                        : std::wstring{L"Loaded model: " + modelTitle + L"."};
        }
    }
    catch (winrt::hresult_error const& error)
    {
        LogDiagnosticsException(
            L"model.residency",
            L"Updating model residency failed.",
            error);
        result.errorSummary = L"Couldn't update model residency: " +
                              std::wstring(error.message().c_str(), error.message().size());
        return result;
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"model.residency",
            L"Updating model residency failed.",
            error);
        result.errorSummary = L"Couldn't update model residency: " + ToWideMessage(error);
        return result;
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"model.residency",
            L"Updating model residency failed.");
        result.errorSummary = L"Couldn't update model residency.";
        return result;
    }

    LogDiagnosticsInfo(
        selectedModelLoaded ? L"model.unloaded" : L"model.loaded",
        selectedModelLoaded ? L"Selected model unloaded." : L"Selected model loaded.",
        L"title=" + modelTitle + L"; path=" + modelPath);
    return result;
}
} // namespace Stereo2Spatial
