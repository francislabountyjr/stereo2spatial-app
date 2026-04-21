#include "Shell/Navigation/ShellSectionWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSectionWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SectionPresentationBuildsStableHeadingsAndVisibility)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SectionActivationPlanKeepsSettingsSpecificFollowupsTogether)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(SectionPresentationBuildsStableHeadingsAndVisibility){
                                    auto const library = BuildShellSectionPresentation(ShellViewSection::Library);
Assert::AreEqual(L"Music library", library.subtitle.c_str());
Assert::AreEqual(L"Library", library.heading.c_str());
Assert::IsTrue(library.libraryVisible);
Assert::IsFalse(library.settingsVisible);

auto const about = BuildShellSectionPresentation(ShellViewSection::About);
Assert::AreEqual(L"Project details", about.subtitle.c_str());
Assert::AreEqual(L"About", about.heading.c_str());
Assert::IsTrue(about.aboutVisible);
Assert::IsFalse(about.historyVisible);

auto const settings = BuildShellSectionPresentation(ShellViewSection::Settings);
Assert::AreEqual(L"Settings", settings.subtitle.c_str());
Assert::AreEqual(L"Settings", settings.heading.c_str());
Assert::IsTrue(settings.settingsVisible);
Assert::IsFalse(settings.queueVisible);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SectionActivationPlanKeepsSettingsSpecificFollowupsTogether)
{
    auto const library = BuildShellSectionActivationPlan(
        ShellViewSection::Library,
        true);
    Assert::IsTrue(library.clearSettingsInventoryExpansion);
    Assert::IsTrue(library.queueThemeVisualProbe);

    auto const settings = BuildShellSectionActivationPlan(
        ShellViewSection::Settings,
        false);
    Assert::IsFalse(settings.clearSettingsInventoryExpansion);
    Assert::IsFalse(settings.queueThemeVisualProbe);
}
}
;
}
