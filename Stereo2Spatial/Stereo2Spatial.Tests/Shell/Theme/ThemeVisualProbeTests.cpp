#include "Shell/Theme/ThemeVisualProbe.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellThemeVisualProbeTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ThemeVisualProbeSnapshotFallsBackToPaletteAndMissingMarkers)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ThemeVisualProbeSnapshotMapsSectionAndCounts)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(ThemeVisualProbeSnapshotFallsBackToPaletteAndMissingMarkers){
                                    auto const palette = AppThemePaletteForPreset(kAppThemePresetMidnightGold);

auto const snapshot = BuildShellThemeVisualProbeSnapshot(
    {
        .operation = L"section_navigation",
        .presetId = std::wstring{kAppThemePresetMidnightGold},
        .palette = palette,
    });

Assert::AreEqual(L"section_navigation", snapshot.operation.c_str());
Assert::AreEqual(std::wstring{kAppThemePresetMidnightGold}.c_str(), snapshot.presetId.c_str());
Assert::AreEqual(ThemeColorHex(palette.textStrong).c_str(), snapshot.strongColor.c_str());
Assert::AreEqual(ThemeColorHex(palette.textMuted).c_str(), snapshot.mutedColor.c_str());
Assert::AreEqual(L"missing", snapshot.comboColor.c_str());
Assert::AreEqual(L"missing", snapshot.toggleColor.c_str());
Assert::AreEqual(L"missing", snapshot.toggleOnFillColor.c_str());
Assert::AreEqual(L"missing", snapshot.toggleKnobOnColor.c_str());
Assert::AreEqual(L"missing", snapshot.searchColor.c_str());
Assert::AreEqual(L"missing", snapshot.titleBarColor.c_str());
Assert::AreEqual(L"missing", snapshot.navigationColor.c_str());
Assert::AreEqual(L"missing", snapshot.commandBarColor.c_str());
Assert::AreEqual(L"missing", snapshot.seekSliderValueColor.c_str());
Assert::AreEqual(L"missing", snapshot.seekSliderThumbColor.c_str());
Assert::AreEqual(L"missing", snapshot.volumeSliderValueColor.c_str());
Assert::AreEqual(L"missing", snapshot.volumeSliderThumbColor.c_str());
Assert::AreEqual(L"none", snapshot.holdouts.c_str());
Assert::AreEqual(L"missing", snapshot.librarySampleText.c_str());
Assert::AreEqual(L"missing", snapshot.librarySampleColor.c_str());
Assert::AreEqual(L"missing", snapshot.queueSampleText.c_str());
Assert::AreEqual(L"missing", snapshot.queueSampleColor.c_str());
Assert::AreEqual(L"missing", snapshot.historySampleText.c_str());
Assert::AreEqual(L"missing", snapshot.historySampleColor.c_str());
Assert::AreEqual(ThemeColorHex(palette.textStrong).c_str(), snapshot.paletteStrongColor.c_str());
Assert::AreEqual(ThemeColorHex(palette.textMuted).c_str(), snapshot.paletteMutedColor.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ThemeVisualProbeSnapshotMapsSectionAndCounts)
{
    auto const snapshot = BuildShellThemeVisualProbeSnapshot(
        {
            .operation = L"theme_reset",
            .presetId = std::wstring{kAppThemePresetVerdantForge},
            .palette = AppThemePaletteForPreset(kAppThemePresetVerdantForge),
            .section = ShellViewSection::Settings,
            .visibleTrackCount = 12,
            .visibleQueueCount = 3,
            .visibleHistoryCount = 4,
        });

    Assert::AreEqual(L"settings", snapshot.sectionId.c_str());
    Assert::AreEqual(static_cast<uint32_t>(12), snapshot.visibleTrackCount);
    Assert::AreEqual(static_cast<uint32_t>(3), snapshot.visibleQueueCount);
    Assert::AreEqual(static_cast<uint32_t>(4), snapshot.visibleHistoryCount);
}
}
;
}
