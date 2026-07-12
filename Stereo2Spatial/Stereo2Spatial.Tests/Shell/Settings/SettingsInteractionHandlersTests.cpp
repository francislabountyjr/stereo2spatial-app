#include "Shell/Settings/SettingsInteractionHandlers.h"

#include <CppUnitTest.h>

#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct SettingsInteractionHarness
{
    ::Stereo2Spatial::ShellSettingsCoordinator settingsCoordinator;
    bool crashDumpCollectionSupported = false;
    bool crashDumpCollectionEnabled = false;
    int queueProjectionRefreshCount = 0;
    std::wstring loggedEventName;
    std::wstring loggedMessage;
    std::vector<std::wstring> raisedProperties;
    std::optional<double> updatedControlValue;

    [[nodiscard]] ::Stereo2Spatial::ShellSettingsInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellSettingsInteractionContext{
            .settingsCoordinator = &settingsCoordinator,
            .crashDumpCollectionSupported =
                [this]()
            {
                return crashDumpCollectionSupported;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedProperties.emplace_back(propertyName);
            },
            .queueProjectionRefresh =
                [this]()
            {
                ++queueProjectionRefreshCount;
            },
            .applyCrashDumpCollectionSetting =
                [this](bool const enabled)
            {
                crashDumpCollectionEnabled = enabled;
            },
            .logDiagnosticsInfo =
                [this](std::wstring_view const eventName, std::wstring_view const message)
            {
                loggedEventName = eventName;
                loggedMessage = message;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSettingsInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BooleanSettingInteractionsRaiseExpectedProperties)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(StartupTraceAndCrashDumpInteractionsNormalizeUnsupportedCrashDumpRequests)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ArtifactPolicyInteractionsRaiseCoupledPropertiesAndRefreshProjection)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(QueueCompletionNotificationsInteractionRaisesProperty)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(GenerationSettingInteractionsRaiseSummaryAndNormalizeControlValue)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(BooleanSettingInteractionsRaiseExpectedProperties){
                                                                        SettingsInteractionHarness harness;
auto const context = harness.BuildContext();

::Stereo2Spatial::ExecuteRestoreLastSessionSettingInteraction(context, false);
::Stereo2Spatial::ExecutePreferGpuSettingInteraction(context, false);

Assert::AreEqual(static_cast<size_t>(3), harness.raisedProperties.size());
Assert::AreEqual(L"RestoreLastSessionEnabled", harness.raisedProperties[0].c_str());
Assert::AreEqual(L"PreferGpuEnabled", harness.raisedProperties[1].c_str());
Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[2].c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(StartupTraceAndCrashDumpInteractionsNormalizeUnsupportedCrashDumpRequests)
{
    SettingsInteractionHarness harness;
    Assert::IsTrue(harness.settingsCoordinator.SetCollectStartupTracesEnabled(true));
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteCollectStartupTracesSettingInteraction(context, false);
    ::Stereo2Spatial::ExecuteCollectCrashDumpsSettingInteraction(context, true);

    Assert::AreEqual(
        L"diagnostics.startup_traces_setting",
        harness.loggedEventName.c_str());
    Assert::AreEqual(
        L"Startup trace collection disabled.",
        harness.loggedMessage.c_str());
    Assert::IsFalse(harness.crashDumpCollectionEnabled);
    Assert::AreEqual(static_cast<size_t>(2), harness.raisedProperties.size());
    Assert::AreEqual(L"CollectStartupTracesEnabled", harness.raisedProperties[0].c_str());
    Assert::AreEqual(L"CollectCrashDumpsEnabled", harness.raisedProperties[1].c_str());
}

TEST_METHOD(ArtifactPolicyInteractionsRaiseCoupledPropertiesAndRefreshProjection)
{
    SettingsInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteAutoDeleteSpatialArtifactSettingInteraction(context, true);
    ::Stereo2Spatial::ExecuteAutoSkipBinauralArtifactSettingInteraction(context, true);

    Assert::AreEqual(2, harness.queueProjectionRefreshCount);
    Assert::AreEqual(static_cast<size_t>(5), harness.raisedProperties.size());
    Assert::AreEqual(L"AutoDeleteSpatialArtifactEnabled", harness.raisedProperties[0].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[1].c_str());
    Assert::AreEqual(L"AutoDeleteSpatialArtifactEnabled", harness.raisedProperties[2].c_str());
    Assert::AreEqual(L"AutoSkipBinauralArtifactEnabled", harness.raisedProperties[3].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[4].c_str());
}

TEST_METHOD(QueueCompletionNotificationsInteractionRaisesProperty)
{
    SettingsInteractionHarness harness;
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteQueueCompletionNotificationsSettingInteraction(context, true);

    Assert::AreEqual(static_cast<size_t>(1), harness.raisedProperties.size());
    Assert::AreEqual(L"QueueCompletionNotificationsEnabled", harness.raisedProperties[0].c_str());
}

TEST_METHOD(GenerationSettingInteractionsRaiseSummaryAndNormalizeControlValue)
{
    SettingsInteractionHarness harness;
    Assert::IsTrue(harness.settingsCoordinator.SetGenerationSolverSteps(256.0));
    Assert::IsTrue(harness.settingsCoordinator.SetGenerationSeed(42.0));
    auto const context = harness.BuildContext();

    ::Stereo2Spatial::ExecuteGenerationSolverSelectionInteraction(context, L" Euler ");
    ::Stereo2Spatial::ExecuteGenerationSolverStepsInteraction(
        context,
        999.0,
        999.0,
        [&harness](double const normalizedValue)
        {
            harness.updatedControlValue = normalizedValue;
        });
    ::Stereo2Spatial::ExecuteGenerationSamplingOrderSelectionInteraction(
        context,
        L"window-major");
    ::Stereo2Spatial::ExecuteGenerationSeedInteraction(
        context,
        -100.0,
        -100.0,
        [&harness](double const normalizedValue)
        {
            harness.updatedControlValue = normalizedValue;
        });

    Assert::AreEqual(static_cast<size_t>(8), harness.raisedProperties.size());
    Assert::AreEqual(L"GenerationSolverSelectionIndex", harness.raisedProperties[0].c_str());
    Assert::AreEqual(L"GenerationSolverStepsEnabled", harness.raisedProperties[1].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[2].c_str());
    Assert::AreEqual(L"GenerationSolverSteps", harness.raisedProperties[3].c_str());
    Assert::AreEqual(L"GenerationSamplingOrderSelectionIndex", harness.raisedProperties[4].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[5].c_str());
    Assert::AreEqual(L"GenerationSeed", harness.raisedProperties[6].c_str());
    Assert::AreEqual(L"LibraryQueueDefaultsSummary", harness.raisedProperties[7].c_str());
    Assert::IsTrue(harness.updatedControlValue.has_value());
    Assert::AreEqual(0.0, *harness.updatedControlValue, 0.001);
}
}
;
}
