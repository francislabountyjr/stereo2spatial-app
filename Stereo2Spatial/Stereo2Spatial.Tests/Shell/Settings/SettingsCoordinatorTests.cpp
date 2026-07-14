#include "Shell/Settings/SettingsCoordinator.h"

#include <CppUnitTest.h>

#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSettingsCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadPersistedStateNormalizesGenerationDefaultsAndArtifactPolicy)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ArtifactPolicyTogglesStayMutuallyExclusive)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(GenerationSettingMutationsIgnoreNoOpsAndClampValues)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(GenerationSolverSelectionMappingStaysCoordinatorOwned)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(LibraryQueueDefaultsSummaryReflectsConfiguredPolicy)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(LoadPersistedStateNormalizesGenerationDefaultsAndArtifactPolicy){
                                                                        ::Stereo2Spatial::ShellSettingsCoordinator coordinator;
coordinator.LoadPersistedState({
    .restoreLastSessionEnabled = false,
    .collectStartupTracesEnabled = false,
    .collectCrashDumpsEnabled = true,
    .preferGpuEnabled = false,
    .autoDeleteSpatialArtifactEnabled = true,
    .autoSkipBinauralArtifactEnabled = true,
    .queueCompletionNotificationsEnabled = true,
    .generationSolverId = L" AUTO ",
    .generationSolverSteps = std::numeric_limits<double>::quiet_NaN(),
    .generationSeed = -5.0,
});

Assert::IsFalse(coordinator.RestoreLastSessionEnabled());
Assert::IsFalse(coordinator.CollectStartupTracesEnabled());
Assert::IsTrue(coordinator.CollectCrashDumpsEnabled());
Assert::IsFalse(coordinator.PreferGpuEnabled());
Assert::IsFalse(coordinator.AutoDeleteSpatialArtifactEnabled());
Assert::IsTrue(coordinator.AutoSkipBinauralArtifactEnabled());
Assert::IsTrue(coordinator.QueueCompletionNotificationsEnabled());
Assert::AreEqual(L"auto", coordinator.GenerationSolverId().c_str());
Assert::IsFalse(coordinator.GenerationSolverStepsEnabled());
Assert::AreEqual(
    static_cast<int64_t>(s2s::model::kDefaultInferenceSolverSteps),
    coordinator.GenerationSolverSteps());
Assert::AreEqual(L"timestep_major", coordinator.GenerationSamplingOrderId().c_str());
Assert::AreEqual(
    static_cast<int64_t>(s2s::model::kMinimumInferenceSeed),
    coordinator.GenerationSeed());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ArtifactPolicyTogglesStayMutuallyExclusive)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;

    auto change = coordinator.SetAutoDeleteSpatialArtifactEnabled(true);
    Assert::IsTrue(change.changed);
    Assert::IsTrue(change.autoDeleteSpatialArtifactChanged);
    Assert::IsFalse(change.autoSkipBinauralArtifactChanged);
    Assert::IsTrue(coordinator.AutoDeleteSpatialArtifactEnabled());
    Assert::IsFalse(coordinator.AutoSkipBinauralArtifactEnabled());

    change = coordinator.SetAutoSkipBinauralArtifactEnabled(true);
    Assert::IsTrue(change.changed);
    Assert::IsTrue(change.autoDeleteSpatialArtifactChanged);
    Assert::IsTrue(change.autoSkipBinauralArtifactChanged);
    Assert::IsFalse(coordinator.AutoDeleteSpatialArtifactEnabled());
    Assert::IsTrue(coordinator.AutoSkipBinauralArtifactEnabled());
}

TEST_METHOD(GenerationSettingMutationsIgnoreNoOpsAndClampValues)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;

    Assert::IsTrue(coordinator.SetGenerationSolverId(L"heun"));
    Assert::IsTrue(coordinator.GenerationSolverStepsEnabled());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L" Euler "));
    Assert::AreEqual(L"euler", coordinator.GenerationSolverId().c_str());

    Assert::IsFalse(coordinator.SetGenerationSolverSteps(
        static_cast<double>(s2s::model::kDefaultInferenceSolverSteps)));
    Assert::IsTrue(coordinator.SetGenerationSolverSteps(999.0));
    Assert::AreEqual(static_cast<int64_t>(256), coordinator.GenerationSolverSteps());
    Assert::IsTrue(coordinator.SetGenerationSolverSteps(0.0));
    Assert::AreEqual(static_cast<int64_t>(1), coordinator.GenerationSolverSteps());

    Assert::IsTrue(coordinator.SetGenerationSamplingOrderId(L" Window-Major "));
    Assert::AreEqual(L"window_major", coordinator.GenerationSamplingOrderId().c_str());
    Assert::IsFalse(coordinator.SetGenerationSamplingOrderId(L"window_major"));

    Assert::IsFalse(coordinator.SetGenerationSeed(
        static_cast<double>(s2s::model::kDefaultInferenceSeed)));
    Assert::IsTrue(coordinator.SetGenerationSeed(-9.0));
    Assert::AreEqual(static_cast<int64_t>(0), coordinator.GenerationSeed());
    Assert::IsTrue(coordinator.SetGenerationSeed(9999.0));
    Assert::AreEqual(static_cast<int64_t>(9999), coordinator.GenerationSeed());
}

TEST_METHOD(GenerationSolverSelectionMappingStaysCoordinatorOwned)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;

    Assert::AreEqual(0, coordinator.GenerationSolverSelectionIndex());
    Assert::AreEqual(
        std::wstring{L"auto"}.c_str(),
        std::wstring{::Stereo2Spatial::ShellSettingsCoordinator::GenerationSolverIdForSelectionIndex(-1)}.c_str());
    Assert::AreEqual(
        std::wstring{L"heun"}.c_str(),
        std::wstring{::Stereo2Spatial::ShellSettingsCoordinator::GenerationSolverIdForSelectionIndex(2)}.c_str());

    Assert::IsTrue(coordinator.SetGenerationSolverId(L"res6s"));
    Assert::AreEqual(1, coordinator.GenerationSolverSelectionIndex());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L"heun"));
    Assert::AreEqual(2, coordinator.GenerationSolverSelectionIndex());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L"midpoint-rk2"));
    Assert::AreEqual(3, coordinator.GenerationSolverSelectionIndex());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L"unipc"));
    Assert::AreEqual(4, coordinator.GenerationSolverSelectionIndex());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L"euler"));
    Assert::AreEqual(5, coordinator.GenerationSolverSelectionIndex());
    Assert::IsTrue(coordinator.SetGenerationSolverId(L"bogus"));
    Assert::AreEqual(0, coordinator.GenerationSolverSelectionIndex());
}

TEST_METHOD(LibraryQueueDefaultsSummaryReflectsConfiguredPolicy)
{
    ::Stereo2Spatial::ShellSettingsCoordinator coordinator;
    coordinator.LoadPersistedState({
        .preferGpuEnabled = false,
        .autoDeleteSpatialArtifactEnabled = true,
        .generationSolverId = L"unipc",
        .generationSolverSteps = 24.0,
        .generationSeed = 9001.0,
    });

    auto summary = coordinator.BuildLibraryQueueDefaultsSummary(
        L"Stereo2Spatial Base",
        true,
        false);
    Assert::AreEqual(
        L"Using Stereo2Spatial Base for 7.1.4 surround audio.",
        summary.c_str());

    Assert::AreEqual(L"No style", coordinator.GenerationMixStyleDisplayName().c_str());
    Assert::AreEqual(
        L"Generates without a sound style.",
        coordinator.GenerationMixStyleDescription().c_str());
    Assert::AreEqual(
        L"whole song",
        ::Stereo2Spatial::ShellSettingsCoordinator::GenerationSamplingOrderDisplayName(
            L"timestep_major")
            .c_str());
    Assert::AreEqual(
        L"section by section",
        ::Stereo2Spatial::ShellSettingsCoordinator::GenerationSamplingOrderDisplayName(
            L"window_major")
            .c_str());

    summary = coordinator.BuildLibraryQueueDefaultsSummary(
        L"Stereo2Spatial Waveform",
        true,
        false,
        true,
        true);
    Assert::AreEqual(
        L"Using Stereo2Spatial Waveform for headphone audio. Sound style: No style.",
        summary.c_str());

    Assert::IsTrue(coordinator.SetGenerationMixStyleModeId(L"cinematic"));
    Assert::AreEqual(L"Cinematic", coordinator.GenerationMixStyleDisplayName().c_str());
    Assert::AreEqual(
        L"Creates a bigger, more dramatic sound.",
        coordinator.GenerationMixStyleDescription().c_str());
    summary = coordinator.BuildLibraryQueueDefaultsSummary(
        L"Stereo2Spatial Waveform",
        true,
        false,
        true,
        true);
    Assert::AreEqual(
        L"Using Stereo2Spatial Waveform for headphone audio. Sound style: Cinematic.",
        summary.c_str());

    Assert::IsTrue(coordinator.SetGenerationMixStyleModeId(L"custom"));
    Assert::AreEqual(L"Custom", coordinator.GenerationMixStyleDisplayName().c_str());
    Assert::AreEqual(
        L"Uses your custom sound style.",
        coordinator.GenerationMixStyleDescription().c_str());

    summary = coordinator.BuildLibraryQueueDefaultsSummary(
        {},
        false,
        true);
    Assert::AreEqual(L"No model selected.", summary.c_str());
}
}
;
}
