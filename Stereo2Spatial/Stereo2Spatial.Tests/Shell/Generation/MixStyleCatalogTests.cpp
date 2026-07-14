#include "Shell/Generation/MixStyleCatalog.h"
#include "Shell/Settings/SettingsCoordinator.h"

#include <CppUnitTest.h>

#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(MixStyleCatalogTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(AppOwnedSchemasExposeOnlyKnownModelControlOrders)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(PresetsProjectInTrainingOrderWithNeutralMissingLayoutValues)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                BEGIN_TEST_METHOD_ATTRIBUTE(CoordinatorDefaultsUnconditionedAndNeverLeaksStyleIntoUnsupportedModels)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            BEGIN_TEST_METHOD_ATTRIBUTE(MovingKnobSelectsCustomAndClampsNormalizedValues)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(AppOwnedSchemasExposeOnlyKnownModelControlOrders){
                                                            auto const directSchema = ResolveMixStyleSchema(
                                                                s2s::model::SpatialModelArchitecture::Waveform,
                                                                s2s::model::SpatialOutputMode::DirectBinaural,
                                                                2,
                                                                10);
Assert::IsTrue(directSchema == MixStyleSchema::DirectBinaural10);
auto const directControls = MixStyleControlsForSchema(directSchema);
Assert::AreEqual(size_t{10}, directControls.size());
Assert::AreEqual(L"center_focus", directControls.front()->id.data());
Assert::AreEqual(L"ambience_amount", directControls[4]->id.data());
Assert::AreEqual(L"motion_amount", directControls.back()->id.data());

auto const speakerSchema = ResolveMixStyleSchema(
    s2s::model::SpatialModelArchitecture::Waveform,
    s2s::model::SpatialOutputMode::SpeakerLayout,
    12,
    13);
Assert::IsTrue(speakerSchema == MixStyleSchema::SpeakerLayout13);
auto const speakerControls = MixStyleControlsForSchema(speakerSchema);
Assert::AreEqual(size_t{13}, speakerControls.size());
Assert::AreEqual(L"rear_depth", speakerControls[4]->id.data());
Assert::AreEqual(L"height_amount", speakerControls[5]->id.data());
Assert::AreEqual(L"lfe_amount", speakerControls[6]->id.data());

auto const& controls = CanonicalMixStyleControls();
constexpr std::array<std::wstring_view, kCanonicalMixStyleControlCount>
    expectedControlDescriptions{
        L"Moves more of the sound toward the center.",
        L"Keeps vocals and lead sounds centered.",
        L"Controls how wide the sound feels in front.",
        L"Controls how much the sound wraps around you.",
        L"Controls how much sound you hear behind you.",
        L"Controls how much sound appears above you.",
        L"Controls the deepest bass in supported speaker setups.",
        L"Controls how spacious or room-like the sound feels.",
        L"Controls how precise each sound's position feels.",
        L"Controls the difference between narrow and wide moments.",
        L"Controls how much choruses and bigger sections open up.",
        L"Controls how widely lead sounds spread.",
        L"Controls how much sounds move around you over time.",
    };
for (size_t index = 0; index < controls.size(); ++index)
{
    Assert::AreEqual(
        expectedControlDescriptions[index].data(),
        controls[index].description.data());
}

Assert::IsTrue(
    ResolveMixStyleSchema(
        s2s::model::SpatialModelArchitecture::LegacyVae,
        s2s::model::SpatialOutputMode::SpeakerLayout,
        12,
        13) == MixStyleSchema::Unsupported);
Assert::IsTrue(
    ResolveMixStyleSchema(
        s2s::model::SpatialModelArchitecture::Waveform,
        s2s::model::SpatialOutputMode::DirectBinaural,
        2,
        13) == MixStyleSchema::Unsupported);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(PresetsProjectInTrainingOrderWithNeutralMissingLayoutValues)
{
    constexpr std::array<std::wstring_view, 7> expectedPresetDescriptions{
        L"A natural, even sound that works well for most tracks.",
        L"Keeps vocals and lead sounds clearly in front.",
        L"Makes the sound feel wider while keeping the center clear.",
        L"Creates a spacious, roomier sound with softer placement.",
        L"Creates a bigger, more dramatic sound.",
        L"Adds more movement and opens up bigger sections.",
        L"Keeps the sound close, focused, and less roomy.",
    };
    auto const& presets = MixStylePresets();
    for (size_t index = 0; index < presets.size(); ++index)
    {
        Assert::AreEqual(
            expectedPresetDescriptions[index].data(),
            presets[index].description.data());
    }

    auto const* intimate = FindMixStylePreset(L"intimate");
    Assert::IsNotNull(intimate);

    auto const direct = ProjectMixStyleValues(
        MixStyleSchema::DirectBinaural10,
        intimate->values);
    Assert::AreEqual(size_t{10}, direct.size());
    Assert::AreEqual(0.78f, direct[0], 0.0001f);
    Assert::AreEqual(0.20f, direct[4], 0.0001f);
    Assert::AreEqual(0.18f, direct[9], 0.0001f);

    auto const full = ProjectMixStyleValues(
        MixStyleSchema::SpeakerLayout13,
        intimate->values);
    Assert::AreEqual(size_t{13}, full.size());
    Assert::AreEqual(0.5f, full[4], 0.0001f);
    Assert::AreEqual(0.5f, full[5], 0.0001f);
    Assert::AreEqual(0.5f, full[6], 0.0001f);
    Assert::AreEqual(0.20f, full[7], 0.0001f);
}

TEST_METHOD(CoordinatorDefaultsUnconditionedAndNeverLeaksStyleIntoUnsupportedModels)
{
    ShellSettingsCoordinator coordinator;
    Assert::AreEqual(L"unconditioned", coordinator.GenerationMixStyleModeId().c_str());
    Assert::AreEqual(0, coordinator.GenerationMixStylePresetSelectionIndex());
    Assert::IsFalse(
        coordinator.GenerationMixStyleValues(
                       s2s::model::SpatialModelArchitecture::Waveform,
                       s2s::model::SpatialOutputMode::DirectBinaural,
                       2,
                       10)
            .has_value());

    Assert::IsTrue(coordinator.SetGenerationMixStyleModeId(L"intimate"));
    auto direct = coordinator.GenerationMixStyleValues(
        s2s::model::SpatialModelArchitecture::Waveform,
        s2s::model::SpatialOutputMode::DirectBinaural,
        2,
        10);
    Assert::IsTrue(direct.has_value());
    Assert::AreEqual(size_t{10}, direct->size());

    auto const legacy = coordinator.GenerationMixStyleValues(
        s2s::model::SpatialModelArchitecture::LegacyVae,
        s2s::model::SpatialOutputMode::SpeakerLayout,
        12,
        0);
    Assert::IsFalse(legacy.has_value());
    Assert::AreEqual(L"intimate", coordinator.GenerationMixStyleModeId().c_str());

    direct = coordinator.GenerationMixStyleValues(
        s2s::model::SpatialModelArchitecture::Waveform,
        s2s::model::SpatialOutputMode::DirectBinaural,
        2,
        10);
    Assert::IsTrue(direct.has_value());
    Assert::AreEqual(0.78f, (*direct)[0], 0.0001f);
}

TEST_METHOD(MovingKnobSelectsCustomAndClampsNormalizedValues)
{
    ShellSettingsCoordinator coordinator;
    Assert::IsTrue(coordinator.SetGenerationMixStyleModeId(L"wide_studio"));
    Assert::IsTrue(coordinator.SetGenerationMixStyleControlValue(L"front_width", 0.91));
    Assert::AreEqual(L"custom", coordinator.GenerationMixStyleModeId().c_str());
    Assert::AreEqual(8, coordinator.GenerationMixStylePresetSelectionIndex());
    Assert::AreEqual(0.91, coordinator.GenerationMixStyleControlValue(L"front_width"), 0.0001);

    Assert::IsTrue(coordinator.SetGenerationMixStyleControlValue(
        L"motion_amount",
        std::numeric_limits<double>::quiet_NaN()));
    Assert::AreEqual(0.5, coordinator.GenerationMixStyleControlValue(L"motion_amount"), 0.0001);
    Assert::IsTrue(coordinator.SetGenerationMixStyleControlValue(L"lead_bloom", 4.0));
    Assert::AreEqual(1.0, coordinator.GenerationMixStyleControlValue(L"lead_bloom"), 0.0001);
}
}
;
} // namespace Stereo2Spatial::Tests
