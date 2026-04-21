#include "Shell/Theme/ThemeCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellThemeCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadPersistedThemeRestoresCustomPaletteOverBasePreset)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ApplyPresetSelectionPromotesActivePresetIntoCustomPalette)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ApplyCustomColorPromotesPresetIntoEditableCustomTheme)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ResetCustomThemeToBasePresetClearsCustomEdits)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(PresetSelectionIndexTracksNormalizedPresetState)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(EditableRoleLookupsRejectUnknownRolesAndProtectCustomThemeState)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(LoadPersistedThemeRestoresCustomPaletteOverBasePreset){
                                                                                    ::Stereo2Spatial::ShellThemeCoordinator coordinator;
::Stereo2Spatial::ShellThemePersistedSettings settings;
settings.presetId = std::wstring{::Stereo2Spatial::kAppThemePresetCustom};
settings.customBasePresetId = std::wstring{::Stereo2Spatial::kAppThemePresetCarbonBlue};
settings.customColors.push_back({
    .roleId = L"accent",
    .hexValue = L"#112233",
});

coordinator.LoadPersistedTheme(settings);

Assert::IsTrue(coordinator.IsCustomThemeActive());
Assert::AreEqual(
    std::wstring{::Stereo2Spatial::kAppThemePresetCustom}.c_str(),
    coordinator.PresetId().c_str());
Assert::AreEqual(
    std::wstring{::Stereo2Spatial::kAppThemePresetCarbonBlue}.c_str(),
    coordinator.CustomBasePresetId().c_str());
Assert::AreEqual(
    L"#112233",
    ::Stereo2Spatial::ThemeColorHex(
        coordinator.ResolvedThemePalette().accent)
        .c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ApplyPresetSelectionPromotesActivePresetIntoCustomPalette)
{
    ::Stereo2Spatial::ShellThemeCoordinator coordinator;
    ::Stereo2Spatial::ShellThemePersistedSettings settings;
    settings.presetId = std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge};
    coordinator.LoadPersistedTheme(settings);

    Assert::IsTrue(
        coordinator.ApplyPresetSelection(::Stereo2Spatial::kAppThemePresetCustom));
    Assert::IsTrue(coordinator.IsCustomThemeActive());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge}.c_str(),
        coordinator.CustomBasePresetId().c_str());
    Assert::AreEqual(
        ::Stereo2Spatial::ThemeColorHex(
            ::Stereo2Spatial::AppThemePaletteForPreset(
                ::Stereo2Spatial::kAppThemePresetVerdantForge)
                .accent)
            .c_str(),
        ::Stereo2Spatial::ThemeColorHex(
            coordinator.CustomThemePalette().accent)
            .c_str());
}

TEST_METHOD(ApplyCustomColorPromotesPresetIntoEditableCustomTheme)
{
    ::Stereo2Spatial::ShellThemeCoordinator coordinator;
    ::Stereo2Spatial::ShellThemePersistedSettings settings;
    settings.presetId = std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold};
    coordinator.LoadPersistedTheme(settings);

    Assert::IsTrue(coordinator.ApplyCustomColor(
        L"text_strong",
        winrt::Windows::UI::Color{255, 0x21, 0x43, 0x65}));
    Assert::IsTrue(coordinator.IsCustomThemeActive());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetMidnightGold}.c_str(),
        coordinator.CustomBasePresetId().c_str());
    Assert::AreEqual(
        L"#214365",
        coordinator.ThemeColorHexForRole(L"text_strong").c_str());
}

TEST_METHOD(ResetCustomThemeToBasePresetClearsCustomEdits)
{
    ::Stereo2Spatial::ShellThemeCoordinator coordinator;
    ::Stereo2Spatial::ShellThemePersistedSettings settings;
    settings.presetId = std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge};
    coordinator.LoadPersistedTheme(settings);
    Assert::IsTrue(coordinator.ApplyCustomColor(
        L"accent",
        winrt::Windows::UI::Color{255, 0x44, 0x55, 0x66}));

    auto const resetPresetId = coordinator.ResetCustomThemeToBasePreset();

    Assert::IsFalse(coordinator.IsCustomThemeActive());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetVerdantForge}.c_str(),
        resetPresetId.c_str());
    Assert::AreEqual(
        ::Stereo2Spatial::ThemeColorHex(
            ::Stereo2Spatial::AppThemePaletteForPreset(resetPresetId).accent)
            .c_str(),
        ::Stereo2Spatial::ThemeColorHex(
            coordinator.CustomThemePalette().accent)
            .c_str());
}

TEST_METHOD(PresetSelectionIndexTracksNormalizedPresetState)
{
    ::Stereo2Spatial::ShellThemeCoordinator coordinator;

    Assert::AreEqual(0, coordinator.PresetSelectionIndex());
    Assert::IsTrue(coordinator.ApplyPresetSelection(::Stereo2Spatial::kAppThemePresetVerdantForge));
    Assert::AreEqual(1, coordinator.PresetSelectionIndex());
    Assert::IsTrue(coordinator.ApplyPresetSelection(::Stereo2Spatial::kAppThemePresetCarbonBlue));
    Assert::AreEqual(2, coordinator.PresetSelectionIndex());
    Assert::IsTrue(coordinator.ApplyPresetSelection(::Stereo2Spatial::kAppThemePresetCustom));
    Assert::AreEqual(3, coordinator.PresetSelectionIndex());
    Assert::IsTrue(coordinator.ApplyPresetSelection(L"invalid"));
    Assert::AreEqual(0, coordinator.PresetSelectionIndex());
}

TEST_METHOD(EditableRoleLookupsRejectUnknownRolesAndProtectCustomThemeState)
{
    ::Stereo2Spatial::ShellThemeCoordinator coordinator;
    coordinator.LoadPersistedTheme({
        .presetId = std::wstring{::Stereo2Spatial::kAppThemePresetCarbonBlue},
    });

    auto const accentColor = coordinator.TryEditableThemeRoleColor(L"accent");
    auto const accentHex = coordinator.TryEditableThemeRoleHex(L"accent");

    Assert::IsTrue(accentColor.has_value());
    Assert::IsTrue(accentHex.has_value());
    Assert::AreEqual(
        coordinator.ThemeColorHexForRole(L"accent").c_str(),
        accentHex->c_str());

    Assert::IsFalse(coordinator.IsEditableThemeRole(L"unknown_role"));
    Assert::IsFalse(coordinator.TryEditableThemeRoleColor(L"unknown_role").has_value());
    Assert::IsFalse(coordinator.TryEditableThemeRoleHex(L"unknown_role").has_value());
    Assert::IsFalse(coordinator.ApplyCustomColor(
        L"unknown_role",
        winrt::Windows::UI::Color{255, 0x12, 0x34, 0x56}));
    Assert::IsFalse(coordinator.IsCustomThemeActive());
    Assert::AreEqual(
        std::wstring{::Stereo2Spatial::kAppThemePresetCarbonBlue}.c_str(),
        coordinator.PresetId().c_str());
}
}
;
}
