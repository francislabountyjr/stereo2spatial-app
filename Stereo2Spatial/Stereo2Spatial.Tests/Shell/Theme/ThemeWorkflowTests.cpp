#include "Shell/Theme/ThemeWorkflow.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellThemeWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadPersistedThemeWithRecoveryRestoresDefaultAndPersistsIt)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ApplyThemePresetSelectionWithRollbackRestoresPreviousThemeOnFailure)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ApplyCustomThemeColorWithRollbackPersistsSuccessfulMutation)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResetCustomThemeToBasePresetWithRollbackReturnsResetPreset)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ThemeMutationUiPlansAndProbeDetailsStayDeterministic)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(LoadPersistedThemeWithRecoveryRestoresDefaultAndPersistsIt){
                                                                        ShellThemePersistedSettings persistedState{
                                                                            .presetId = std::wstring{kAppThemePresetCustom},
                                                                            .customBasePresetId = std::wstring{kAppThemePresetVerdantForge},
                                                                            .customColors = {ShellThemePersistedColor{.roleId = L"accent", .hexValue = L"#123456"}},
                                                                        };
ShellThemePersistedSettings savedState;

ShellThemeCoordinator coordinator;
int applyCount = 0;
auto const result = LoadPersistedThemeWithRecovery(
    coordinator,
    [&]()
    {
        return persistedState;
    },
    [&](ShellThemeCoordinator const& persistedThemeCoordinator)
    {
        savedState = persistedThemeCoordinator.BuildPersistedSettings();
    },
    [&](std::wstring_view const operation)
    {
        ++applyCount;
        return operation == L"startup_theme_restore_recovery";
    });

Assert::IsTrue(result.recoveredWithDefaultTheme);
Assert::AreEqual(2, applyCount);
Assert::AreEqual(std::wstring{kAppThemePresetMidnightGold}.c_str(), coordinator.PresetId().c_str());
Assert::AreEqual(std::wstring{kAppThemePresetMidnightGold}.c_str(), savedState.presetId.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ApplyThemePresetSelectionWithRollbackRestoresPreviousThemeOnFailure)
{
    ShellThemeCoordinator coordinator;
    coordinator.LoadPersistedTheme(ShellThemePersistedSettings{
        .presetId = std::wstring{kAppThemePresetMidnightGold},
    });

    std::vector<std::wstring> operations;
    auto const result = ApplyThemePresetSelectionWithRollback(
        coordinator,
        kAppThemePresetVerdantForge,
        [](ShellThemeCoordinator const&) {},
        [&](std::wstring_view const operation)
        {
            operations.emplace_back(operation);
            return false;
        });

    Assert::IsTrue(result.changed);
    Assert::IsFalse(result.applied);
    Assert::IsTrue(result.rolledBack);
    Assert::AreEqual(std::wstring{kAppThemePresetMidnightGold}.c_str(), coordinator.PresetId().c_str());
    Assert::AreEqual(static_cast<size_t>(2), operations.size());
    Assert::AreEqual(L"theme_preset_change", operations.front().c_str());
    Assert::AreEqual(L"theme_preset_change_rollback", operations.back().c_str());
}

TEST_METHOD(ApplyCustomThemeColorWithRollbackPersistsSuccessfulMutation)
{
    ShellThemeCoordinator coordinator;
    coordinator.LoadPersistedTheme(ShellThemePersistedSettings{
        .presetId = std::wstring{kAppThemePresetMidnightGold},
    });
    ShellThemePersistedSettings savedState;

    auto const result = ApplyCustomThemeColorWithRollback(
        coordinator,
        L"accent",
        winrt::Windows::UI::Color{255, 0x22, 0x44, 0x66},
        [&](ShellThemeCoordinator const& persistedThemeCoordinator)
        {
            savedState = persistedThemeCoordinator.BuildPersistedSettings();
        },
        [](std::wstring_view)
        {
            return true;
        });

    Assert::IsTrue(result.changed);
    Assert::IsTrue(result.applied);
    Assert::IsFalse(result.rolledBack);
    Assert::IsTrue(coordinator.IsCustomThemeActive());
    Assert::AreEqual(L"#224466", coordinator.ThemeColorHexForRole(L"accent").c_str());

    Assert::AreEqual(std::wstring{kAppThemePresetCustom}.c_str(), savedState.presetId.c_str());
    auto const accent = std::find_if(
        savedState.customColors.begin(),
        savedState.customColors.end(),
        [](ShellThemePersistedColor const& color)
        {
            return color.roleId == L"accent";
        });
    Assert::IsTrue(accent != savedState.customColors.end());
    Assert::AreEqual(L"#224466", accent->hexValue.c_str());
}

TEST_METHOD(ResetCustomThemeToBasePresetWithRollbackReturnsResetPreset)
{
    ShellThemeCoordinator coordinator;
    coordinator.LoadPersistedTheme(ShellThemePersistedSettings{
        .presetId = std::wstring{kAppThemePresetVerdantForge},
    });
    Assert::IsTrue(coordinator.ApplyCustomColor(
        L"text_strong",
        winrt::Windows::UI::Color{255, 0x10, 0x20, 0x30}));

    auto const result = ResetCustomThemeToBasePresetWithRollback(
        coordinator,
        [](ShellThemeCoordinator const&) {},
        [](std::wstring_view)
        {
            return true;
        });

    Assert::IsTrue(result.changed);
    Assert::IsTrue(result.applied);
    Assert::IsFalse(result.rolledBack);
    Assert::AreEqual(std::wstring{kAppThemePresetVerdantForge}.c_str(), result.basePresetId.c_str());
    Assert::IsFalse(coordinator.IsCustomThemeActive());
}

TEST_METHOD(ThemeMutationUiPlansAndProbeDetailsStayDeterministic)
{
    auto const unchangedPresetPlan = BuildThemePresetMutationUiPlan({}, true);
    Assert::IsFalse(unchangedPresetPlan.raiseThemePropertyChanges);
    Assert::IsFalse(unchangedPresetPlan.themeProbeOperation.has_value());
    Assert::IsTrue(unchangedPresetPlan.actionSummary.empty());

    auto const appliedPresetPlan = BuildThemePresetMutationUiPlan(
        {
            .changed = true,
            .applied = true,
            .rolledBack = false,
            .presetId = std::wstring{kAppThemePresetVerdantForge},
        },
        true);
    Assert::IsTrue(appliedPresetPlan.raiseThemePropertyChanges);
    Assert::IsTrue(appliedPresetPlan.themeProbeOperation.has_value());
    Assert::AreEqual(L"theme_preset_change", appliedPresetPlan.themeProbeOperation->c_str());
    Assert::AreEqual(L"Applied the Verdant Forge theme.", appliedPresetPlan.actionSummary.c_str());

    auto const rolledBackColorPlan = BuildThemeColorMutationUiPlan(
        {
            .changed = true,
            .applied = false,
            .rolledBack = true,
        },
        L"accent");
    Assert::IsTrue(rolledBackColorPlan.raiseThemePropertyChanges);
    Assert::AreEqual(
        L"Couldn't apply that theme color. Restored the previous palette.",
        rolledBackColorPlan.actionSummary.c_str());

    auto const resetPlan = BuildThemeResetMutationUiPlan(
        {
            .changed = true,
            .applied = true,
            .rolledBack = false,
            .basePresetId = std::wstring{kAppThemePresetMidnightGold},
        });
    Assert::IsTrue(resetPlan.raiseThemePropertyChanges);
    Assert::IsTrue(resetPlan.themeProbeOperation.has_value());
    Assert::AreEqual(L"theme_reset", resetPlan.themeProbeOperation->c_str());
    Assert::AreEqual(
        L"Reset the custom palette back to Midnight Gold.",
        resetPlan.actionSummary.c_str());

    auto const details = BuildThemeVisualProbeDetails(
        {
            .operation = L"theme_reset",
            .presetId = L"midnight_gold",
            .strongColor = L"#111111",
            .mutedColor = L"#222222",
            .comboColor = L"#333333",
            .toggleColor = L"#444444",
            .toggleOnFillColor = L"#555555",
            .toggleKnobOnColor = L"#666666",
            .searchColor = L"#777777",
            .titleBarColor = L"#888888",
            .navigationColor = L"#999999",
            .commandBarColor = L"#AAAAAA",
            .seekSliderValueColor = L"#BBBBBB",
            .seekSliderThumbColor = L"#CCCCCC",
            .volumeSliderValueColor = L"#DDDDDD",
            .volumeSliderThumbColor = L"#EEEEEE",
            .holdouts = L"none",
            .sectionId = L"settings",
            .visibleTrackCount = 12,
            .visibleQueueCount = 3,
            .visibleHistoryCount = 4,
            .librarySampleText = L"Track",
            .librarySampleColor = L"#010101",
            .queueSampleText = L"Queued",
            .queueSampleColor = L"#020202",
            .historySampleText = L"Done",
            .historySampleColor = L"#030303",
            .paletteStrongColor = L"#FAFAFA",
            .paletteMutedColor = L"#ABABAB",
        });
    Assert::IsTrue(details.find(L"operation=theme_reset") != std::wstring::npos);
    Assert::IsTrue(details.find(L"section=settings") != std::wstring::npos);
    Assert::IsTrue(details.find(L"visible_tracks=12") != std::wstring::npos);
    Assert::IsTrue(details.find(L"palette_muted=#ABABAB") != std::wstring::npos);
}
}
;
}
