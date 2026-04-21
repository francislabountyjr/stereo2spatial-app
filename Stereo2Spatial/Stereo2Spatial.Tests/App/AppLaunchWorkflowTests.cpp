#include "TestSupport.h"

#include "AppLaunchWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(AppLaunchWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(MergeLaunchOverridesBackfillsMissingValuesWithoutOverwritingExplicitInputs)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildAppLaunchPlanRedirectsOnlySecondaryInstances)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildPrimaryActivationDispatchActionCoversPendingAndForegroundPaths)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(MergeLaunchOverridesBackfillsMissingValuesWithoutOverwritingExplicitInputs){
                                                TemporaryDirectory temp(L"app_launch_workflow_merge");

auto launchOverrides = LaunchOverrides{};
launchOverrides.windowTitleSuffix = L"[cli]";
launchOverrides.simulatePlayback = true;

auto fileOverrides = LaunchOverrides{};
fileOverrides.stateRootPath = (temp.Path() / L"state").wstring();
fileOverrides.settingsNamespace = L"automation_profile";
fileOverrides.windowTitleSuffix = L"[file]";
fileOverrides.disableQueueWorker = true;
fileOverrides.simulateGeneration = true;

auto const mergedOverrides =
    MergeLaunchOverrides(launchOverrides, fileOverrides);
auto const contract = ResolveLaunchIsolationContract(mergedOverrides);

Assert::AreEqual(L"[cli]", mergedOverrides.windowTitleSuffix.c_str());
Assert::IsTrue(mergedOverrides.simulatePlayback);
Assert::IsTrue(mergedOverrides.disableQueueWorker);
Assert::IsTrue(mergedOverrides.simulateGeneration);
Assert::AreEqual(fileOverrides.stateRootPath.c_str(), mergedOverrides.stateRootPath.c_str());
Assert::AreEqual(fileOverrides.settingsNamespace.c_str(), mergedOverrides.settingsNamespace.c_str());
Assert::IsTrue(contract.usingAutomationOverrides);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildAppLaunchPlanRedirectsOnlySecondaryInstances)
{
    TemporaryDirectory temp(L"app_launch_plan");

    auto overrides = LaunchOverrides{};
    overrides.stateRootPath = (temp.Path() / L"state").wstring();
    overrides.settingsNamespace = L"automation_profile";
    auto const isolation = ResolveLaunchIsolationContract(overrides);

    auto const currentPlan = BuildAppLaunchPlan(isolation, true);
    Assert::IsFalse(currentPlan.shouldRedirectToPrimaryInstance);
    Assert::IsTrue(currentPlan.shouldRegisterPrimaryActivationHandler);
    Assert::IsTrue(currentPlan.shouldAcquireStateRootLease);

    auto const redirectedPlan = BuildAppLaunchPlan(isolation, false);
    Assert::IsTrue(redirectedPlan.shouldRedirectToPrimaryInstance);
    Assert::IsFalse(redirectedPlan.shouldRegisterPrimaryActivationHandler);
    Assert::IsFalse(redirectedPlan.shouldAcquireStateRootLease);
}

TEST_METHOD(BuildPrimaryActivationDispatchActionCoversPendingAndForegroundPaths)
{
    Assert::IsTrue(
        BuildPrimaryActivationDispatchAction(false, false) ==
        PrimaryActivationDispatchAction::SetPendingWindowActivation);
    Assert::IsTrue(
        BuildPrimaryActivationDispatchAction(true, true) ==
        PrimaryActivationDispatchAction::EnqueueActivateMainWindow);
    Assert::IsTrue(
        BuildPrimaryActivationDispatchAction(true, false) ==
        PrimaryActivationDispatchAction::ActivateMainWindowImmediately);
}
}
;
}
