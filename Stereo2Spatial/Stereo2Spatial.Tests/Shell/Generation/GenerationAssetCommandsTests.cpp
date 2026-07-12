#include "Shell/Generation/GenerationAssetCommands.h"

#include <CppUnitTest.h>

#include <exception>
#include <memory>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;
using namespace Windows::Foundation;

namespace
{
IAsyncOperation<hstring> ImmediateHStringAsync(std::wstring value)
{
    co_return hstring{value};
}

template <typename TFactory>
void RunAsyncAction(TFactory&& factory)
{
    std::exception_ptr failure;
    std::thread worker(
        [&failure, factory = std::forward<TFactory>(factory)]() mutable
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                factory().get();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        });
    worker.join();
    if (failure != nullptr)
    {
        std::rethrow_exception(failure);
    }
}

::Stereo2Spatial::ShellGenerationAssetCommandContext BuildDefaultContext()
{
    ::Stereo2Spatial::ShellGenerationAssetCommandContext context;
    context.managedModelsPath = L"C:\\managed-models";
    context.hrtfAssetsPath = L"C:\\managed-hrtfs";
    context.pickFolderPathAsync =
        [](auto const)
    {
        return ImmediateHStringAsync(L"");
    };
    context.selectedModelDetails =
        []()
    {
        return std::optional<::Stereo2Spatial::ShellSelectedModelDetails>{};
    };
    context.generationAssetsUiState =
        []()
    {
        return ::Stereo2Spatial::ShellGenerationAssetsUiState{};
    };
    context.preferGpuEnabled =
        []()
    {
        return true;
    };
    context.ensureModelInventoryLoaded =
        []() {};
    context.persistSelectedModelPath =
        [](std::wstring) {};
    context.persistSelectedHrtfPath =
        [](std::wstring) {};
    context.reportRecommendedModelDownloadProgress =
        [](std::wstring) {};
    context.updateActionSummary =
        [](hstring const&) {};
    context.raiseGenerationPropertyChanges =
        []() {};
    context.raiseLibraryPropertyChanges =
        []() {};
    context.refreshNativeModelResidencyState =
        []() {};
    context.queueRefresh =
        [](hstring const&) {};
    context.reportUnexpectedAsyncFailure =
        [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {};
    context.executeLocalModelImport =
        [](std::filesystem::path const&)
    {
        return ::Stereo2Spatial::ShellLocalModelImportExecutionResult{};
    };
    context.executeHrtfImport =
        [](std::filesystem::path const&, std::filesystem::path const&)
    {
        return ::Stereo2Spatial::ShellImportedHrtfExecutionResult{};
    };
    context.executeRecommendedModelDownload =
        [](
            std::filesystem::path const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{};
    };
    context.executeCatalogModelDownload =
        [](
            std::filesystem::path const&,
            std::wstring_view,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{};
    };
    context.executeModelResidencyTransition =
        [](auto const&, auto const&, bool)
    {
        return ::Stereo2Spatial::ShellModelResidencyExecutionResult{};
    };
    return context;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellGenerationAssetCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteToggleModelResidencyCommandRejectsUnavailableModel)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteImportModelCommandPersistsSelectionAndQueuesRefresh)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDownloadRecommendedModelCommandReportsProgressAndPersistsSelection)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDownloadCatalogModelCommandRoutesSelectedModelId)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDownloadRecommendedModelCommandMarksBusyBeforeBackgroundWorkStarts)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDownloadRecommendedModelCommandSupportsTemporaryContextAcrossSuspension)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteImportHrtfCommandPersistsSelectionAndRefreshesLibrary)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ExecuteToggleModelResidencyCommandRejectsUnavailableModel){
                                                                                                auto context = BuildDefaultContext();
std::wstring actionSummary;
bool executeCalled = false;
context.updateActionSummary =
    [&actionSummary](hstring const& summary)
{
    actionSummary = summary.c_str();
};
context.executeModelResidencyTransition =
    [&executeCalled](auto const&, auto const&, bool)
{
    executeCalled = true;
    return ::Stereo2Spatial::ShellModelResidencyExecutionResult{};
};

::Stereo2Spatial::ShellGenerationAssetOperationState state;
RunAsyncAction(
    [&]()
    {
        return ::Stereo2Spatial::ExecuteToggleModelResidencyCommandAsync(
            context,
            ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
    });

Assert::AreEqual(L"Select a validated model bundle before loading it.", actionSummary.c_str());
Assert::IsFalse(executeCalled);
Assert::IsFalse(state.modelResidencyOperationInFlight);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteImportModelCommandPersistsSelectionAndQueuesRefresh)
{
    auto context = BuildDefaultContext();
    std::wstring persistedModelPath;
    std::wstring refreshSummary;
    int generationRaiseCount = 0;
    context.pickFolderPathAsync =
        [](auto const)
    {
        return ImmediateHStringAsync(L"C:\\incoming-model");
    };
    context.persistSelectedModelPath =
        [&persistedModelPath](std::wstring selectedModelPath)
    {
        persistedModelPath = std::move(selectedModelPath);
    };
    context.queueRefresh =
        [&refreshSummary](hstring const& summary)
    {
        refreshSummary = summary.c_str();
    };
    context.raiseGenerationPropertyChanges =
        [&generationRaiseCount]()
    {
        ++generationRaiseCount;
    };
    context.executeLocalModelImport =
        [](std::filesystem::path const&)
    {
        return ::Stereo2Spatial::ShellLocalModelImportExecutionResult{
            .selectedModelPath = L"C:\\managed-models\\bundle",
            .displayName = L"bundle",
        };
    };

    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteImportModelCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(L"C:\\managed-models\\bundle", persistedModelPath.c_str());
    Assert::AreEqual(L"Selected model: bundle.", refreshSummary.c_str());
    Assert::AreEqual(2, generationRaiseCount);
    Assert::IsFalse(state.importModelInFlight);
}

TEST_METHOD(ExecuteDownloadRecommendedModelCommandReportsProgressAndPersistsSelection)
{
    auto context = BuildDefaultContext();
    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    Assert::AreEqual(
        L"Choose an approved model to download.",
        state.recommendedModelDownloadSummary.c_str());
    std::wstring persistedModelPath;
    std::wstring progressSummary;
    std::wstring refreshSummary;
    int ensureModelInventoryLoadedCount = 0;
    int generationRaiseCount = 0;
    context.ensureModelInventoryLoaded =
        [&ensureModelInventoryLoadedCount]()
    {
        ++ensureModelInventoryLoadedCount;
    };
    context.persistSelectedModelPath =
        [&persistedModelPath](std::wstring selectedModelPath)
    {
        persistedModelPath = std::move(selectedModelPath);
    };
    context.reportRecommendedModelDownloadProgress =
        [&progressSummary](std::wstring summary)
    {
        progressSummary = std::move(summary);
    };
    context.queueRefresh =
        [&refreshSummary](hstring const& summary)
    {
        refreshSummary = summary.c_str();
    };
    context.raiseGenerationPropertyChanges =
        [&generationRaiseCount]()
    {
        ++generationRaiseCount;
    };
    context.executeRecommendedModelDownload =
        [&state, &generationRaiseCount](
            std::filesystem::path const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const& progressCallback,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
    {
        Assert::IsTrue(state.downloadRecommendedModelInFlight);
        Assert::AreEqual(
            L"Inspecting the recommended model repository...",
            state.recommendedModelDownloadSummary.c_str());
        Assert::AreEqual(1, generationRaiseCount);
        Assert::IsFalse(cancellationCallback && cancellationCallback());
        progressCallback(::Stereo2Spatial::HuggingFaceDownloadProgress{
            .headline = L"Downloading weights",
            .detail = L"Downloading model.safetensors",
            .completedFileCount = 1,
            .totalFileCount = 2,
        });
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{
            .downloadedFolderPath = L"C:\\managed-models\\recommended",
            .displayName = L"recommended",
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDownloadRecommendedModelCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(L"Downloading model.safetensors (1/2 files)", progressSummary.c_str());
    Assert::AreEqual(L"C:\\managed-models\\recommended", persistedModelPath.c_str());
    Assert::AreEqual(L"Downloaded model.", refreshSummary.c_str());
    Assert::AreEqual(L"Model downloaded and validated.", state.recommendedModelDownloadSummary.c_str());
    Assert::AreEqual(1, ensureModelInventoryLoadedCount);
    Assert::AreEqual(2, generationRaiseCount);
    Assert::IsFalse(state.downloadRecommendedModelInFlight);
}

TEST_METHOD(ExecuteDownloadCatalogModelCommandRoutesSelectedModelId)
{
    auto context = BuildDefaultContext();
    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    std::wstring routedModelId;
    std::wstring persistedModelPath;
    context.persistSelectedModelPath =
        [&persistedModelPath](std::wstring selectedModelPath)
    {
        persistedModelPath = std::move(selectedModelPath);
    };
    context.executeCatalogModelDownload =
        [&state, &routedModelId](
            std::filesystem::path const&,
            std::wstring_view const modelId,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        Assert::IsTrue(state.downloadRecommendedModelInFlight);
        routedModelId = modelId;
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{
            .downloadedFolderPath = L"C:\\managed-models\\v2",
            .displayName = L"Stereo2Spatial V2",
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDownloadCatalogModelCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state),
                L"stereo2spatial-v2");
        });

    Assert::AreEqual(L"stereo2spatial-v2", routedModelId.c_str());
    Assert::AreEqual(L"stereo2spatial-v2", state.downloadModelId.c_str());
    Assert::AreEqual(L"C:\\managed-models\\v2", persistedModelPath.c_str());
    Assert::IsFalse(state.downloadRecommendedModelInFlight);
}

TEST_METHOD(ExecuteDownloadRecommendedModelCommandSkipsInventoryReloadWhenModelAlreadySelected)
{
    auto context = BuildDefaultContext();
    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    int ensureModelInventoryLoadedCount = 0;
    context.generationAssetsUiState =
        []()
    {
        return ::Stereo2Spatial::ShellGenerationAssetsUiState{
            .selectedModelPath = L"C:\\managed-models\\current",
        };
    };
    context.ensureModelInventoryLoaded =
        [&ensureModelInventoryLoadedCount]()
    {
        ++ensureModelInventoryLoadedCount;
    };
    context.executeRecommendedModelDownload =
        [](
            std::filesystem::path const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{
            .downloadedFolderPath = L"C:\\managed-models\\recommended",
            .displayName = L"recommended",
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDownloadRecommendedModelCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(0, ensureModelInventoryLoadedCount);
    Assert::IsFalse(state.downloadRecommendedModelInFlight);
}

TEST_METHOD(ExecuteDownloadRecommendedModelCommandMarksBusyBeforeBackgroundWorkStarts)
{
    auto context = BuildDefaultContext();
    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    std::wstring actionSummary;
    std::wstring summaryObservedByDownload;
    int generationRaiseCount = 0;
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.raiseGenerationPropertyChanges =
        [&generationRaiseCount]()
    {
        ++generationRaiseCount;
    };
    context.executeRecommendedModelDownload =
        [&state, &actionSummary, &summaryObservedByDownload, &generationRaiseCount](
            std::filesystem::path const&,
            ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
            ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
    {
        summaryObservedByDownload = state.recommendedModelDownloadSummary;
        Assert::IsTrue(state.downloadRecommendedModelInFlight);
        Assert::AreEqual(1, generationRaiseCount);
        Assert::AreEqual(
            L"Checking the recommended model...",
            actionSummary.c_str());
        return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{
            .downloadedFolderPath = L"C:\\managed-models\\recommended",
            .displayName = L"recommended",
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDownloadRecommendedModelCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(
        L"Inspecting the recommended model repository...",
        summaryObservedByDownload.c_str());
    Assert::IsFalse(state.downloadRecommendedModelInFlight);
}

TEST_METHOD(ExecuteDownloadRecommendedModelCommandSupportsTemporaryContextAcrossSuspension)
{
    std::weak_ptr<int> lifetimeToken;
    std::wstring persistedModelPath;
    bool tokenAliveDuringDownload = false;

    auto buildTemporaryContext =
        [&]() -> ::Stereo2Spatial::ShellGenerationAssetCommandContext
    {
        auto context = BuildDefaultContext();
        auto token = std::make_shared<int>(42);
        lifetimeToken = token;
        context.persistSelectedModelPath =
            [token, &persistedModelPath](std::wstring selectedModelPath)
        {
            persistedModelPath = std::move(selectedModelPath);
        };
        context.executeRecommendedModelDownload =
            [token, &lifetimeToken, &tokenAliveDuringDownload](
                std::filesystem::path const&,
                ::Stereo2Spatial::HuggingFaceDownloadProgressCallback const&,
                ::Stereo2Spatial::HuggingFaceCancellationCallback const&)
        {
            tokenAliveDuringDownload = !lifetimeToken.expired();
            Assert::IsTrue(tokenAliveDuringDownload);
            return ::Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult{
                .downloadedFolderPath = L"C:\\managed-models\\recommended",
                .displayName = L"recommended",
            };
        };
        return context;
    };

    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDownloadRecommendedModelCommandAsync(
                buildTemporaryContext(),
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(L"C:\\managed-models\\recommended", persistedModelPath.c_str());
    Assert::IsTrue(tokenAliveDuringDownload);
    Assert::IsFalse(state.downloadRecommendedModelInFlight);
}

TEST_METHOD(ExecuteImportHrtfCommandPersistsSelectionAndRefreshesLibrary)
{
    auto context = BuildDefaultContext();
    std::wstring persistedHrtfPath;
    std::wstring refreshSummary;
    int generationRaiseCount = 0;
    int libraryRaiseCount = 0;
    context.pickFolderPathAsync =
        [](auto const)
    {
        return ImmediateHStringAsync(L"C:\\incoming-hrtf");
    };
    context.persistSelectedHrtfPath =
        [&persistedHrtfPath](std::wstring selectedHrtfPath)
    {
        persistedHrtfPath = std::move(selectedHrtfPath);
    };
    context.queueRefresh =
        [&refreshSummary](hstring const& summary)
    {
        refreshSummary = summary.c_str();
    };
    context.raiseGenerationPropertyChanges =
        [&generationRaiseCount]()
    {
        ++generationRaiseCount;
    };
    context.raiseLibraryPropertyChanges =
        [&libraryRaiseCount]()
    {
        ++libraryRaiseCount;
    };
    context.executeHrtfImport =
        [](std::filesystem::path const&, std::filesystem::path const&)
    {
        return ::Stereo2Spatial::ShellImportedHrtfExecutionResult{
            .importedHrtfPath = L"C:\\managed-hrtfs\\Custom HRTF",
            .displayName = L"Custom HRTF",
        };
    };

    ::Stereo2Spatial::ShellGenerationAssetOperationState state;
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteImportHrtfCommandAsync(
                context,
                ::Stereo2Spatial::BindShellGenerationAssetOperationState(state));
        });

    Assert::AreEqual(L"C:\\managed-hrtfs\\Custom HRTF", persistedHrtfPath.c_str());
    Assert::AreEqual(L"Added HRTF folder: Custom HRTF.", refreshSummary.c_str());
    Assert::AreEqual(2, generationRaiseCount);
    Assert::AreEqual(1, libraryRaiseCount);
    Assert::IsFalse(state.importHrtfInFlight);
}
}
;
}
