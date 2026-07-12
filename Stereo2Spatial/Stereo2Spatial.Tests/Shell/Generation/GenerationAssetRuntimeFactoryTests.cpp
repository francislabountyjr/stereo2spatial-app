#include "Shell/Generation/GenerationAssetRuntimeFactory.h"

#include <CppUnitTest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct GenerationAssetRuntimeHarness
{
    std::wstring selectedModelPath = L"C:\\models\\selected";
    std::wstring selectedHrtfPath = L"C:\\hrtfs\\selected";
    std::wstring loadedRuntimeModelPath = L"C:\\models\\loaded";
    std::wstring recommendedModelDownloadSummary = L"Idle";
    ::Stereo2Spatial::ShellMaintenanceOperationState maintenanceOperationState{
        .importLibraryRootInFlight = true,
        .rescanLibraryInFlight = true,
    };
    ::Stereo2Spatial::ShellGenerationAssetOperationState generationAssetOperationState{
        .importModelInFlight = true,
        .importHrtfInFlight = false,
        .downloadRecommendedModelInFlight = true,
        .modelResidencyOperationInFlight = true,
    };
    ::Stereo2Spatial::ShellLibraryQueueOperationState libraryQueueOperationState{
        .workerInFlight = true,
    };
    std::optional<::Stereo2Spatial::ShellSelectedModelDetails> selectedModelDetails{
        ::Stereo2Spatial::ShellSelectedModelDetails{
            .title = L"Atlas",
            .status = L"Validated",
            .pathText = L"C:\\models\\selected",
        }};
    bool preferGpuEnabled = true;
    std::vector<std::pair<std::wstring, std::wstring>> savedStrings;
    std::vector<std::wstring> propertyChangedNames;

    [[nodiscard]] ::Stereo2Spatial::ShellGenerationAssetRuntimeServices BuildServices()
    {
        generationAssetOperationState.recommendedModelDownloadSummary =
            recommendedModelDownloadSummary;
        return ::Stereo2Spatial::ShellGenerationAssetRuntimeServices{
            .dispatcher = nullptr,
            .managedModelsPath = L"C:\\managed-models",
            .hrtfAssetsPath = L"C:\\managed-hrtfs",
            .selectedModelPath = &selectedModelPath,
            .selectedHrtfPath = &selectedHrtfPath,
            .loadedRuntimeModelPath = &loadedRuntimeModelPath,
            .recommendedModelDownloadSummary = &recommendedModelDownloadSummary,
            .maintenanceOperationState = &maintenanceOperationState,
            .generationAssetOperationState = &generationAssetOperationState,
            .libraryQueueOperationState = &libraryQueueOperationState,
            .pickFolderPathAsync = {},
            .selectedModelDetails =
                [this]()
            {
                return selectedModelDetails;
            },
            .preferGpuEnabled =
                [this]()
            {
                return preferGpuEnabled;
            },
            .saveString =
                [this](std::wstring_view const key, std::wstring_view const value)
            {
                savedStrings.emplace_back(key, value);
            },
            .updateActionSummary = {},
            .raiseGenerationPropertyChanges = {},
            .raiseLibraryPropertyChanges = {},
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                propertyChangedNames.emplace_back(propertyName);
            },
            .refreshNativeModelResidencyState = {},
            .queueRefresh = {},
            .reportUnexpectedAsyncFailure = {},
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellGenerationAssetRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellGenerationAssetCommandContextBuildsLiveUiState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellGenerationAssetCommandContextPersistsSelectionsAndSettings)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellGenerationAssetCommandContextReportsDownloadProgressAndRaisesPropertyChange)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellGenerationAssetCommandContextRoutesCatalogModelDownloads)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(BuildShellGenerationAssetCommandContextBuildsLiveUiState){
                                                            GenerationAssetRuntimeHarness harness;
auto const context = ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
    harness.BuildServices());

auto state = context.generationAssetsUiState();
Assert::AreEqual(L"C:\\models\\selected", state.selectedModelPath.c_str());
Assert::AreEqual(L"C:\\models\\loaded", state.loadedRuntimeModelPath.c_str());
Assert::IsTrue(state.importLibraryRootInFlight);
Assert::IsTrue(state.importModelInFlight);
Assert::IsTrue(state.downloadRecommendedModelInFlight);
Assert::IsTrue(state.rescanLibraryInFlight);
Assert::IsTrue(state.modelResidencyOperationInFlight);
Assert::IsTrue(state.libraryQueueWorkerInFlight);

harness.loadedRuntimeModelPath = L"C:\\models\\loaded-next";
state = context.generationAssetsUiState();
Assert::AreEqual(L"C:\\models\\loaded-next", state.loadedRuntimeModelPath.c_str());

auto const selectedModel = context.selectedModelDetails();
Assert::IsTrue(selectedModel.has_value());
Assert::AreEqual(L"Atlas", selectedModel->title.c_str());
Assert::IsTrue(context.preferGpuEnabled());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellGenerationAssetCommandContextPersistsSelectionsAndSettings)
{
    GenerationAssetRuntimeHarness harness;
    auto const context = ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
        harness.BuildServices());

    context.persistSelectedModelPath(L"C:\\managed-models\\atlas");
    context.persistSelectedHrtfPath(L"C:\\managed-hrtfs\\custom");

    Assert::AreEqual(L"C:\\managed-models\\atlas", harness.selectedModelPath.c_str());
    Assert::AreEqual(L"C:\\managed-hrtfs\\custom", harness.selectedHrtfPath.c_str());
    Assert::AreEqual(size_t{2}, harness.savedStrings.size());
    Assert::AreEqual(L"selected_model_path", harness.savedStrings[0].first.c_str());
    Assert::AreEqual(L"C:\\managed-models\\atlas", harness.savedStrings[0].second.c_str());
    Assert::AreEqual(L"selected_hrtf_path", harness.savedStrings[1].first.c_str());
    Assert::AreEqual(L"C:\\managed-hrtfs\\custom", harness.savedStrings[1].second.c_str());
}

TEST_METHOD(BuildShellGenerationAssetCommandContextReportsDownloadProgressAndRaisesPropertyChange)
{
    GenerationAssetRuntimeHarness harness;
    auto const context = ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(
        harness.BuildServices());

    context.reportRecommendedModelDownloadProgress(L"Downloading model.safetensors");

    Assert::AreEqual(
        L"Downloading model.safetensors",
        harness.recommendedModelDownloadSummary.c_str());
    Assert::AreEqual(size_t{1}, harness.propertyChangedNames.size());
    Assert::AreEqual(
        L"HuggingFaceModelDownloadSummary",
        harness.propertyChangedNames[0].c_str());
}

TEST_METHOD(BuildShellGenerationAssetCommandContextRoutesCatalogModelDownloads)
{
    GenerationAssetRuntimeHarness harness;
    auto services = harness.BuildServices();
    std::wstring routedModelId;
    services.executeCatalogModelDownload =
        [&routedModelId](
            std::filesystem::path const&,
            std::wstring_view const modelId,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        routedModelId = modelId;
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{};
    };

    auto const context = ::Stereo2Spatial::BuildShellGenerationAssetCommandContext(services);
    (void)context.executeCatalogModelDownload(
        L"C:\\managed-models",
        L"stereo2spatial-v2",
        {},
        {});

    Assert::AreEqual(L"stereo2spatial-v2", routedModelId.c_str());
}
}
;
}
