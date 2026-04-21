#include "Shell/Theme/ThemeInteractionHandlers.h"

#include <CppUnitTest.h>

#include <functional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct ThemeInteractionHarness
{
    ::Stereo2Spatial::ShellThemeCoordinator themeCoordinator;
    ::Stereo2Spatial::ShellThemePersistedSettings persistedThemeSettings;
    ::Stereo2Spatial::ShellThemePersistedSettings savedThemeSettings;
    std::function<bool(std::wstring_view)> applyTheme =
        [](std::wstring_view)
    {
        return true;
    };
    std::vector<std::wstring> appliedOperations;
    std::vector<std::wstring> raisedProperties;
    std::vector<std::wstring> queuedThemeProbeOperations;
    std::vector<std::wstring> actionSummaries;
    std::vector<std::wstring> warningEvents;
    std::vector<std::wstring> warningMessages;
    std::vector<std::wstring> warningDetails;

    [[nodiscard]] ::Stereo2Spatial::ShellThemeInteractionContext BuildContext()
    {
        return ::Stereo2Spatial::ShellThemeInteractionContext{
            .themeCoordinator = &themeCoordinator,
            .settingsStore = nullptr,
            .loadThemeSettings =
                [this]()
            {
                return persistedThemeSettings;
            },
            .persistTheme =
                [this](::Stereo2Spatial::ShellThemeCoordinator const& persistedThemeCoordinator)
            {
                savedThemeSettings = persistedThemeCoordinator.BuildPersistedSettings();
            },
            .tryApplyThemeResources =
                [this](std::wstring_view const operation)
            {
                appliedOperations.emplace_back(operation);
                return applyTheme ? applyTheme(operation) : true;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedProperties.emplace_back(propertyName);
            },
            .queueThemeVisualProbe =
                [this](std::wstring_view const operation)
            {
                queuedThemeProbeOperations.emplace_back(operation);
            },
            .updateActionSummary =
                [this](std::wstring_view const summary)
            {
                actionSummaries.emplace_back(summary);
            },
            .logDiagnosticsWarning =
                [this](
                    std::wstring_view const eventName,
                    std::wstring_view const message,
                    std::wstring_view const details)
            {
                warningEvents.emplace_back(eventName);
                warningMessages.emplace_back(message);
                warningDetails.emplace_back(details);
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellThemeInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ThemePresetSelectionStateDefersDropdownCommit)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ThemePresetSelectionInteractionAppliesUiPlanAndPropertyFanout)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ThemePresetSelectionRollbackResyncsWithoutThemeFanout)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ThemeColorAndResetInteractionsApplyExpectedUiEffects)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(LoadPersistedThemeInteractionRecoversAndLogsWarning)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ThemeColorInteractionIgnoresInvalidRoleIds)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(ThemePresetSelectionStateDefersDropdownCommit){
                                                                                    ::Stereo2Spatial::ShellThemeInteractionState state;

auto const deferredPresetId = ::Stereo2Spatial::HandleThemePresetSelectionChanged(
    state,
    ::Stereo2Spatial::kAppThemePresetVerdantForge,
    true);

Assert::IsFalse(deferredPresetId.has_value());
Assert::AreEqual(
    std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge}.c_str(),
    state.pendingPresetId.c_str());

auto const appliedPresetId = ::Stereo2Spatial::TakePendingThemePresetSelection(state);

Assert::IsTrue(appliedPresetId.has_value());
Assert::AreEqual(
    std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge}.c_str(),
    appliedPresetId->c_str());
Assert::IsTrue(state.pendingPresetId.empty());

auto const immediatePresetId = ::Stereo2Spatial::HandleThemePresetSelectionChanged(
    state,
    ::Stereo2Spatial::kAppThemePresetCarbonBlue,
    false);

Assert::IsTrue(immediatePresetId.has_value());
Assert::AreEqual(
    std::wstring{::Stereo2Spatial::kAppThemePresetCarbonBlue}.c_str(),
    immediatePresetId->c_str());
Assert::IsTrue(state.pendingPresetId.empty());
Assert::IsFalse(::Stereo2Spatial::HandleThemePresetSelectionChanged(state, L"", false).has_value());
Assert::IsFalse(::Stereo2Spatial::TakePendingThemePresetSelection(state).has_value());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ThemePresetSelectionInteractionAppliesUiPlanAndPropertyFanout)
{
    ThemeInteractionHarness harness;

    ::Stereo2Spatial::ExecuteThemePresetSelectionInteraction(
        harness.BuildContext(),
        ::Stereo2Spatial::kAppThemePresetVerdantForge,
        true);

    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge}.c_str(),
        harness.themeCoordinator.PresetId().c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.appliedOperations.size());
    Assert::AreEqual(L"theme_preset_change", harness.appliedOperations[0].c_str());
    Assert::AreEqual(static_cast<size_t>(21), harness.raisedProperties.size());
    Assert::AreEqual(L"IsCustomThemeActive", harness.raisedProperties.front().c_str());
    Assert::AreEqual(L"ThemePresetSelectionIndex", harness.raisedProperties[2].c_str());
    Assert::AreEqual(L"ThemeBorderToneHex", harness.raisedProperties.back().c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.queuedThemeProbeOperations.size());
    Assert::AreEqual(L"theme_preset_change", harness.queuedThemeProbeOperations[0].c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.actionSummaries.size());
    Assert::AreEqual(
        L"Applied the Verdant Forge theme.",
        harness.actionSummaries[0].c_str());
}

TEST_METHOD(ThemePresetSelectionRollbackResyncsWithoutThemeFanout)
{
    ThemeInteractionHarness harness;
    harness.themeCoordinator.LoadPersistedTheme({
        .presetId = std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold},
    });
    harness.applyTheme =
        [](std::wstring_view)
    {
        return false;
    };

    ::Stereo2Spatial::ExecuteThemePresetSelectionInteraction(
        harness.BuildContext(),
        ::Stereo2Spatial::kAppThemePresetVerdantForge,
        true);

    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold}.c_str(),
        harness.themeCoordinator.PresetId().c_str());
    Assert::AreEqual(static_cast<size_t>(21), harness.raisedProperties.size());
    Assert::AreEqual(L"ThemePresetSelectionIndex", harness.raisedProperties[2].c_str());
    Assert::IsTrue(harness.queuedThemeProbeOperations.empty());
    Assert::AreEqual(static_cast<size_t>(1), harness.actionSummaries.size());
    Assert::AreEqual(
        L"Couldn't apply the requested theme. Restored the previous palette.",
        harness.actionSummaries[0].c_str());
    Assert::AreEqual(static_cast<size_t>(2), harness.appliedOperations.size());
    Assert::AreEqual(L"theme_preset_change", harness.appliedOperations[0].c_str());
    Assert::AreEqual(L"theme_preset_change_rollback", harness.appliedOperations[1].c_str());
}

TEST_METHOD(ThemeColorAndResetInteractionsApplyExpectedUiEffects)
{
    ThemeInteractionHarness harness;

    ::Stereo2Spatial::ExecuteThemeColorInteraction(
        harness.BuildContext(),
        L"accent",
        winrt::Windows::UI::Color{255, 0x22, 0x44, 0x66});

    Assert::IsTrue(harness.themeCoordinator.IsCustomThemeActive());
    Assert::AreEqual(L"#224466", harness.themeCoordinator.ThemeColorHexForRole(L"accent").c_str());
    Assert::AreEqual(static_cast<size_t>(21), harness.raisedProperties.size());
    Assert::AreEqual(L"ThemePresetSelectionIndex", harness.raisedProperties[2].c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.queuedThemeProbeOperations.size());
    Assert::AreEqual(L"theme_color_update:accent", harness.queuedThemeProbeOperations[0].c_str());
    Assert::IsTrue(harness.actionSummaries.empty());

    harness.raisedProperties.clear();
    harness.queuedThemeProbeOperations.clear();

    ::Stereo2Spatial::ExecuteResetCustomThemeInteraction(
        harness.BuildContext());

    Assert::IsFalse(harness.themeCoordinator.IsCustomThemeActive());
    Assert::AreEqual(static_cast<size_t>(21), harness.raisedProperties.size());
    Assert::AreEqual(L"ThemePresetSelectionIndex", harness.raisedProperties[2].c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.queuedThemeProbeOperations.size());
    Assert::AreEqual(L"theme_reset", harness.queuedThemeProbeOperations[0].c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.actionSummaries.size());
    Assert::AreEqual(
        L"Reset the custom palette back to Midnight Gold.",
        harness.actionSummaries[0].c_str());
}

TEST_METHOD(LoadPersistedThemeInteractionRecoversAndLogsWarning)
{
    ThemeInteractionHarness harness;
    harness.persistedThemeSettings.presetId = ::Stereo2Spatial::kAppThemePresetCustom;
    harness.persistedThemeSettings.customBasePresetId = ::Stereo2Spatial::kAppThemePresetVerdantForge;
    harness.persistedThemeSettings.customColors.push_back({
        .roleId = L"accent",
        .hexValue = L"#123456",
    });
    harness.applyTheme =
        [](std::wstring_view const operation)
    {
        return operation == L"startup_theme_restore_recovery";
    };

    ::Stereo2Spatial::ExecuteLoadPersistedThemeInteraction(
        harness.BuildContext());

    Assert::AreEqual(static_cast<size_t>(2), harness.appliedOperations.size());
    Assert::AreEqual(L"startup_theme_restore", harness.appliedOperations[0].c_str());
    Assert::AreEqual(L"startup_theme_restore_recovery", harness.appliedOperations[1].c_str());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold}.c_str(),
        harness.themeCoordinator.PresetId().c_str());
    Assert::AreEqual(static_cast<size_t>(1), harness.warningEvents.size());
    Assert::AreEqual(L"shell.theme.recovered", harness.warningEvents[0].c_str());
    Assert::AreEqual(
        L"Recovered from an invalid persisted theme by restoring the default palette.",
        harness.warningMessages[0].c_str());
    Assert::AreEqual(
        (std::wstring{L"preset="} + std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold}).c_str(),
        harness.warningDetails[0].c_str());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold}.c_str(),
        harness.savedThemeSettings.presetId.c_str());
}

TEST_METHOD(ThemeColorInteractionIgnoresInvalidRoleIds)
{
    ThemeInteractionHarness harness;

    ::Stereo2Spatial::ExecuteThemeColorInteraction(
        harness.BuildContext(),
        L"invalid_role",
        winrt::Windows::UI::Color{255, 0x11, 0x22, 0x33});

    Assert::IsFalse(harness.themeCoordinator.IsCustomThemeActive());
    Assert::IsTrue(harness.appliedOperations.empty());
    Assert::IsTrue(harness.raisedProperties.empty());
    Assert::IsTrue(harness.queuedThemeProbeOperations.empty());
    Assert::IsTrue(harness.actionSummaries.empty());
}
}
;
}
