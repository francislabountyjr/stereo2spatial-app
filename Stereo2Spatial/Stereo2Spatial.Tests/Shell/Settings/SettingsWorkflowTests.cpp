#include "Shell/Settings/SettingsWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSettingsWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadShellSettingsNormalizesStateAndLoadsSelections)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ArtifactPolicyMutationsPersistMutuallyExclusiveValues)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BooleanAndGenerationMutationsPersistNormalizedValues)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(DefaultShellSettingsDisableStartupTracingUnlessPersisted)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(CrashDumpSettingClampsToFalseWhenUnsupported)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(NormalizeSelectedDirectoryPathClearsMissingFolder)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(LoadShellSettingsNormalizesStateAndLoadsSelections){
                                                                                    auto const result = ::Stereo2Spatial::NormalizeLoadedShellSettings(
                                                                                        ::Stereo2Spatial::ShellSettingsPersistedState{
                                                                                            .restoreLastSessionEnabled = false,
                                                                                            .collectStartupTracesEnabled = false,
                                                                                            .collectCrashDumpsEnabled = true,
                                                                                            .preferGpuEnabled = false,
                                                                                            .autoDeleteSpatialArtifactEnabled = true,
                                                                                            .autoSkipBinauralArtifactEnabled = true,
                                                                                            .queueCompletionNotificationsEnabled = true,
                                                                                            .generationSolverId = L" AUTO ",
                                                                                            .generationSolverSteps = 999.0,
                                                                                            .generationSeed = -12.0,
                                                                                        },
                                                                                        71.0,
                                                                                        63.0,
                                                                                        57.0,
                                                                                        LR"(C:\models\bundle)",
                                                                                        LR"(C:\hrtfs\default)",
                                                                                        []()
                                                                                        {
                                                                                            return std::wstring{L"Recommended model: repo/test. Click download to add it."};
                                                                                        },
                                                                                        []()
                                                                                        {
                                                                                            return true;
                                                                                        },
                                                                                        [](std::wstring_view const)
                                                                                        {
                                                                                            return true;
                                                                                        });

Assert::IsFalse(result.normalizedSettingsState.restoreLastSessionEnabled);
Assert::IsFalse(result.normalizedSettingsState.collectStartupTracesEnabled);
Assert::IsTrue(result.normalizedSettingsState.collectCrashDumpsEnabled);
Assert::IsFalse(result.normalizedSettingsState.preferGpuEnabled);
Assert::IsFalse(result.normalizedSettingsState.autoDeleteSpatialArtifactEnabled);
Assert::IsTrue(result.normalizedSettingsState.autoSkipBinauralArtifactEnabled);
Assert::IsTrue(result.normalizedSettingsState.queueCompletionNotificationsEnabled);
Assert::AreEqual(L"heun", result.normalizedSettingsState.generationSolverId.c_str());
Assert::AreEqual(256.0, result.normalizedSettingsState.generationSolverSteps, 0.001);
Assert::AreEqual(0.0, result.normalizedSettingsState.generationSeed, 0.001);
Assert::AreEqual(71.0, result.playbackVolumePercent, 0.001);
Assert::AreEqual(63.0, result.comparisonLeftVolumePercent, 0.001);
Assert::AreEqual(57.0, result.comparisonRightVolumePercent, 0.001);
Assert::AreEqual(LR"(C:\models\bundle)", result.selectedModelPath.c_str());
Assert::AreEqual(LR"(C:\hrtfs\default)", result.selectedHrtfPath.c_str());
Assert::IsTrue(result.recommendedModelPolicyAvailable);
Assert::AreEqual(
    L"Recommended model: repo/test. Click download to add it.",
    result.recommendedModelDownloadSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ArtifactPolicyMutationsPersistMutuallyExclusiveValues)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;

    auto deleteResult = ::Stereo2Spatial::ApplyAutoDeleteSpatialArtifactSetting(
        coordinator,
        true);
    Assert::IsTrue(deleteResult.change.changed);
    Assert::IsTrue(deleteResult.persistedAutoDeleteSpatialArtifact);
    Assert::IsFalse(deleteResult.persistedAutoSkipBinauralArtifact);

    auto skipResult = ::Stereo2Spatial::ApplyAutoSkipBinauralArtifactSetting(
        coordinator,
        true);
    Assert::IsTrue(skipResult.change.changed);
    Assert::IsTrue(skipResult.change.autoDeleteSpatialArtifactChanged);
    Assert::IsFalse(skipResult.persistedAutoDeleteSpatialArtifact);
    Assert::IsTrue(skipResult.persistedAutoSkipBinauralArtifact);
}

TEST_METHOD(BooleanAndGenerationMutationsPersistNormalizedValues)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;

    auto const startupTraces = ::Stereo2Spatial::ApplyCollectStartupTracesSetting(
        coordinator,
        true);
    Assert::IsTrue(startupTraces.changed);
    Assert::IsTrue(startupTraces.persistedValue);

    auto const solverSelection = ::Stereo2Spatial::ApplyGenerationSolverSelection(
        coordinator,
        L" Euler ");
    Assert::IsTrue(solverSelection.changed);
    Assert::AreEqual(L"euler", solverSelection.persistedSolverId.c_str());

    auto const solverSteps = ::Stereo2Spatial::ApplyGenerationSolverSteps(
        coordinator,
        999.0);
    Assert::IsTrue(solverSteps.changed);
    Assert::AreEqual(static_cast<int64_t>(256), solverSteps.normalizedSteps);

    auto const seed = ::Stereo2Spatial::ApplyGenerationSeed(
        coordinator,
        -12.0);
    Assert::IsTrue(seed.changed);
    Assert::AreEqual(static_cast<int64_t>(0), seed.normalizedSeed);
}

TEST_METHOD(DefaultShellSettingsDisableStartupTracingUnlessPersisted)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;
    Assert::IsFalse(coordinator.CollectStartupTracesEnabled());

    auto const normalizedPersisted = ::Stereo2Spatial::NormalizeLoadedShellSettings(
        ::Stereo2Spatial::ShellSettingsPersistedState{},
        100.0,
        100.0,
        100.0,
        {},
        {},
        []()
        {
            return std::wstring{L"Recommended model summary"};
        });
    Assert::IsFalse(normalizedPersisted.normalizedSettingsState.collectStartupTracesEnabled);
}

TEST_METHOD(CrashDumpSettingClampsToFalseWhenUnsupported)
{
    auto const normalized = ::Stereo2Spatial::NormalizeLoadedShellSettings(
        ::Stereo2Spatial::ShellSettingsPersistedState{
            .collectCrashDumpsEnabled = true,
        },
        100.0,
        100.0,
        100.0,
        {},
        {},
        []()
        {
            return std::wstring{L"Recommended model summary"};
        },
        []()
        {
            return false;
        });
    Assert::IsFalse(normalized.normalizedSettingsState.collectCrashDumpsEnabled);

    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;
    auto const mutation = ::Stereo2Spatial::ApplyCollectCrashDumpsSetting(
        coordinator,
        true,
        []()
        {
            return false;
        });
    Assert::IsFalse(mutation.changed);
    Assert::IsFalse(mutation.persistedValue);
}

TEST_METHOD(NormalizeSelectedDirectoryPathClearsMissingFolder)
{
    auto const missingPath = ::Stereo2Spatial::NormalizeSelectedDirectoryPath(
        LR"(C:\models\missing)",
        [](std::wstring_view const)
        {
            return false;
        });
    Assert::AreEqual(L"", missingPath.c_str());

    auto const preservedPath = ::Stereo2Spatial::NormalizeSelectedDirectoryPath(
        LR"(C:\models\ready\)",
        [](std::wstring_view const path)
        {
            return path == LR"(C:\models\ready)";
        });
    Assert::AreEqual(LR"(C:\models\ready)", preservedPath.c_str());
}
}
;
}
