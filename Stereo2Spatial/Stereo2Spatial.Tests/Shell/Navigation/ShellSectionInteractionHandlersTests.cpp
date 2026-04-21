#include "Shell/Navigation/ShellSectionInteractionHandlers.h"

#include <CppUnitTest.h>

#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct SectionInteractionHarness
{
    ::Stereo2Spatial::ShellViewSection currentSection = ::Stereo2Spatial::ShellViewSection::Queue;
    bool loadFullModelInventoryInSettings = true;
    std::vector<std::wstring> raisedProperties;
    std::optional<::Stereo2Spatial::ShellSectionActivationPlan> scheduledPlan;

    [[nodiscard]] ::Stereo2Spatial::ShellSectionInteractionContext BuildContext(
        bool const hasSettingsNamespacePrefix)
    {
        return ::Stereo2Spatial::ShellSectionInteractionContext{
            .hasSettingsNamespacePrefix = hasSettingsNamespacePrefix,
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedProperties.emplace_back(propertyName);
            },
            .scheduleActivationFollowups =
                [this](::Stereo2Spatial::ShellSectionActivationPlan const& activationPlan)
            {
                scheduledPlan = activationPlan;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSectionInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SectionSelectionInteractionRaisesStablePropertiesAndClearsSettingsExpansion)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SectionSelectionInteractionSchedulesSettingsFollowups)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(SectionSelectionInteractionRaisesStablePropertiesAndClearsSettingsExpansion){
                                    SectionInteractionHarness harness;

::Stereo2Spatial::ExecuteSectionSelectionInteraction(
    harness.currentSection,
    harness.loadFullModelInventoryInSettings,
    harness.BuildContext(true),
    ::Stereo2Spatial::ShellViewSection::Library);

Assert::AreEqual(
    static_cast<int>(::Stereo2Spatial::ShellViewSection::Library),
    static_cast<int>(harness.currentSection));
Assert::IsFalse(harness.loadFullModelInventoryInSettings);
Assert::IsTrue(harness.scheduledPlan.has_value());
Assert::IsTrue(harness.scheduledPlan->queueThemeVisualProbe);
Assert::AreEqual(static_cast<size_t>(7), harness.raisedProperties.size());
Assert::AreEqual(L"CurrentSectionSubtitle", harness.raisedProperties[0].c_str());
Assert::AreEqual(L"CurrentSectionHeading", harness.raisedProperties[1].c_str());
Assert::AreEqual(L"IsLibrarySectionVisible", harness.raisedProperties[2].c_str());
Assert::AreEqual(L"IsQueueSectionVisible", harness.raisedProperties[3].c_str());
Assert::AreEqual(L"IsHistorySectionVisible", harness.raisedProperties[4].c_str());
Assert::AreEqual(L"IsAboutSectionVisible", harness.raisedProperties[5].c_str());
Assert::AreEqual(L"IsSettingsSectionVisible", harness.raisedProperties[6].c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SectionSelectionInteractionSchedulesSettingsFollowups)
{
    SectionInteractionHarness harness;

    ::Stereo2Spatial::ExecuteSectionSelectionInteraction(
        harness.currentSection,
        harness.loadFullModelInventoryInSettings,
        harness.BuildContext(false),
        ::Stereo2Spatial::ShellViewSection::Settings);

    Assert::AreEqual(
        static_cast<int>(::Stereo2Spatial::ShellViewSection::Settings),
        static_cast<int>(harness.currentSection));
    Assert::IsTrue(harness.loadFullModelInventoryInSettings);
    Assert::IsTrue(harness.scheduledPlan.has_value());
    Assert::IsFalse(harness.scheduledPlan->clearSettingsInventoryExpansion);
    Assert::IsFalse(harness.scheduledPlan->queueThemeVisualProbe);
}
}
;
}
