#include "Shell/Settings/SettingsCommands.h"

#include <CppUnitTest.h>

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Settings/SettingsInteractionHandlers.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
winrt::Stereo2Spatial::ModelInventoryItem MakeModelInventoryItem(
    std::wstring_view const title,
    std::wstring_view const pathText)
{
    return winrt::make<winrt::Stereo2Spatial::implementation::ModelInventoryItem>(
        winrt::hstring{title},
        L"Recommended",
        L"Ready",
        winrt::hstring{pathText},
        L"Ready");
}

struct GenerationSettingsCommandHarness
{
    ::Stereo2Spatial::ShellGenerationSettingsCommandAdapter adapter;
    ::Stereo2Spatial::ShellViewSection currentSection = ::Stereo2Spatial::ShellViewSection::Library;
    ::Stereo2Spatial::ShellCatalogDomainState catalogDomainState;
    ::Stereo2Spatial::ShellConfigurationDomainState configurationDomainState;
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> sectionReadAccess =
        std::make_shared<::Stereo2Spatial::ShellSectionReadAccess>();
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> catalogReadAccess =
        std::make_shared<::Stereo2Spatial::ShellCatalogReadAccess>();
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> configurationReadAccess =
        std::make_shared<::Stereo2Spatial::ShellConfigurationReadAccess>();
    winrt::Stereo2Spatial::ModelInventoryItem selectedModel{nullptr};
    std::wstring selectedModelPath;
    std::wstring actionSummary;
    std::wstring refreshSummary;
    std::wstring downloadCatalogModelId;
    std::vector<std::wstring> raisedPropertyNames;
    std::vector<std::pair<std::wstring, std::wstring>> savedStrings;
    int requestFullInventoryCount = 0;
    int cancelRecommendedModelDownloadCount = 0;
    int refreshCount = 0;

    GenerationSettingsCommandHarness()
    {
        sectionReadAccess->Attach(&currentSection);
        catalogReadAccess->Attach(&catalogDomainState);
        configurationReadAccess->Attach(&configurationDomainState);

        adapter.AttachSectionReadAccess(sectionReadAccess);
        adapter.AttachCatalogReadAccess(catalogReadAccess);
        adapter.AttachConfigurationReadAccess(configurationReadAccess);
        adapter.AttachSettingsInteractionContextFactory(
            [this]()
            {
                return ::Stereo2Spatial::ShellSettingsInteractionContext{
                    .settingsCoordinator = &configurationDomainState.settingsCoordinator,
                    .settingsStore = &configurationDomainState.settingsStore,
                    .raisePropertyChanged =
                        [this](std::wstring_view propertyName)
                    {
                        raisedPropertyNames.emplace_back(propertyName);
                    },
                    .queueProjectionRefresh = []() {},
                    .applyCrashDumpCollectionSetting = [](bool) {},
                    .logDiagnosticsInfo = [](std::wstring_view, std::wstring_view) {},
                };
            });
        adapter.AttachSelectionInteractionContextFactory(
            [this]()
            {
                return ::Stereo2Spatial::ShellSelectionInteractionContext{
                    .raiseLibraryPropertyChanges = []() {},
                    .raisePlaybackPropertyChanges = []() {},
                    .raisePropertyChanged =
                        [this](std::wstring_view propertyName)
                    {
                        raisedPropertyNames.emplace_back(propertyName);
                    },
                    .updateActionSummary =
                        [this](std::wstring_view summary)
                    {
                        actionSummary = summary;
                    },
                    .saveString =
                        [this](std::wstring_view key, std::wstring_view value)
                    {
                        savedStrings.emplace_back(key, value);
                    },
                    .pathTokensEqual =
                        [](std::wstring_view left, std::wstring_view right)
                    {
                        return left == right;
                    },
                };
            });
        adapter.AttachQueueRefreshHandler(
            [this](winrt::hstring const& summary)
            {
                refreshSummary = summary.c_str();
                ++refreshCount;
            });
        adapter.AttachSelectGenerationModelHandler(
            [this](
                ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
                winrt::Stereo2Spatial::ModelInventoryItem const& value)
            {
                ::Stereo2Spatial::ExecuteSelectedModelInteraction(
                    context,
                    selectedModel,
                    selectedModelPath,
                    value,
                    true,
                    true);
            });
        adapter.AttachRequestFullModelInventoryLoadHandler(
            [this]() -> bool
            {
                if (configurationDomainState.loadFullModelInventoryInSettings)
                {
                    return false;
                }

                configurationDomainState.loadFullModelInventoryInSettings = true;
                ++requestFullInventoryCount;
                return true;
            });
        adapter.AttachCancelRecommendedModelDownloadHandler(
            [this]()
            {
                ++cancelRecommendedModelDownloadCount;
            });
        adapter.AttachDownloadCatalogModelHandler(
            [this](std::wstring modelId)
            {
                downloadCatalogModelId = std::move(modelId);
            });
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSettingsCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(GenerationModelSelectionRequiresSettingsSectionAndMutatesSelectionState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(LoadFullModelInventoryInSettingsQueuesRefreshOnceWhenEligible)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(CancelRecommendedModelDownloadUsesExplicitHandler)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(DownloadCatalogModelForwardsSelectedModelId)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(GenerationModelSelectionRequiresSettingsSectionAndMutatesSelectionState){
                                                            GenerationSettingsCommandHarness harness;
auto const recommended = MakeModelInventoryItem(
    L"Atlas bundle",
    LR"(E:\Models\Atlas)");

harness.currentSection = ::Stereo2Spatial::ShellViewSection::Library;
harness.adapter.SelectGenerationModel(recommended);

Assert::AreEqual(L"", harness.selectedModelPath.c_str());
Assert::AreEqual(size_t{0}, harness.savedStrings.size());

harness.currentSection = ::Stereo2Spatial::ShellViewSection::Settings;
harness.adapter.SelectGenerationModel(recommended);

Assert::AreEqual(LR"(E:\Models\Atlas)", harness.selectedModelPath.c_str());
Assert::AreEqual(size_t{1}, harness.savedStrings.size());
Assert::AreEqual(L"selected_model_path", harness.savedStrings.front().first.c_str());
Assert::AreEqual(L"Selected model: Atlas bundle.", harness.actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LoadFullModelInventoryInSettingsQueuesRefreshOnceWhenEligible)
{
    GenerationSettingsCommandHarness harness;
    harness.currentSection = ::Stereo2Spatial::ShellViewSection::Settings;
    harness.catalogDomainState.snapshotState.HasLoadedSnapshot() = true;
    harness.catalogDomainState.snapshotState.LatestSnapshot().modelInventoryFullyLoaded = false;

    harness.adapter.LoadFullModelInventoryInSettings();

    Assert::IsTrue(harness.configurationDomainState.loadFullModelInventoryInSettings);
    Assert::AreEqual(1, harness.requestFullInventoryCount);
    Assert::AreEqual(1, harness.refreshCount);
    Assert::AreEqual(L"Loading models...", harness.refreshSummary.c_str());

    harness.adapter.LoadFullModelInventoryInSettings();

    Assert::AreEqual(1, harness.requestFullInventoryCount);
    Assert::AreEqual(1, harness.refreshCount);
}

TEST_METHOD(CancelRecommendedModelDownloadUsesExplicitHandler)
{
    GenerationSettingsCommandHarness harness;

    harness.adapter.CancelRecommendedModelDownload();

    Assert::AreEqual(1, harness.cancelRecommendedModelDownloadCount);
}

TEST_METHOD(DownloadCatalogModelForwardsSelectedModelId)
{
    GenerationSettingsCommandHarness harness;

    harness.adapter.DownloadCatalogModel(L"stereo2spatial-v2");

    Assert::AreEqual(
        L"stereo2spatial-v2",
        harness.downloadCatalogModelId.c_str());
}
}
;
}
