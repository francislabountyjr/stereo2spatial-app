#include "TestSupport.h"

#include "App/State/StateRootIsolation.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(StateRootIsolationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ResolveLaunchIsolationContractNormalizesAutomationProfiles)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ResolveLaunchIsolationContractRejectsIncompleteAutomationIsolation)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(StateRootLeaseRejectsDuplicateAcquisitionForSameStateRoot)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ResolveLaunchIsolationContractNormalizesAutomationProfiles){
                                                TemporaryDirectory temp(L"state_root_isolation_contract");
auto const normalizedRoot = (temp.Path() / L"state").wstring();

auto firstOverrides = LaunchOverrides{};
firstOverrides.stateRootPath = normalizedRoot;
firstOverrides.settingsNamespace = L"automation_profile";

auto secondOverrides = LaunchOverrides{};
secondOverrides.stateRootPath = normalizedRoot + L"\\.\\";
secondOverrides.settingsNamespace = L"automation_profile";
secondOverrides.windowTitleSuffix = L"[ui]";
secondOverrides.disableQueueWorker = true;

auto const firstContract = ResolveLaunchIsolationContract(firstOverrides);
auto const secondContract = ResolveLaunchIsolationContract(secondOverrides);

Assert::IsTrue(firstContract.usingAutomationOverrides);
Assert::IsTrue(secondContract.usingAutomationOverrides);
Assert::AreEqual(firstContract.resolvedStateRootPath.c_str(), secondContract.resolvedStateRootPath.c_str());
Assert::AreEqual(firstContract.instanceKey.c_str(), secondContract.instanceKey.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ResolveLaunchIsolationContractRejectsIncompleteAutomationIsolation)
{
    auto missingStateRoot = LaunchOverrides{};
    missingStateRoot.settingsNamespace = L"automation_profile";
    missingStateRoot.disableQueueWorker = true;

    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)ResolveLaunchIsolationContract(missingStateRoot); });

    auto missingSettingsNamespace = LaunchOverrides{};
    missingSettingsNamespace.stateRootPath = L"C:\\temp\\stereo2spatial-automation";
    missingSettingsNamespace.simulatePlayback = true;

    Assert::ExpectException<std::runtime_error>([&]()
                                                { (void)ResolveLaunchIsolationContract(missingSettingsNamespace); });
}

TEST_METHOD(StateRootLeaseRejectsDuplicateAcquisitionForSameStateRoot)
{
    TemporaryDirectory temp(L"state_root_lease");
    auto const stateRoot = temp.Path() / L"state";

    auto firstLease = StateRootLease::Acquire(stateRoot.wstring());
    Assert::IsTrue(firstLease.IsHeld());

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto secondLease = StateRootLease::Acquire((stateRoot / L".").wstring());
                (void)secondLease; });
}
}
;
}
