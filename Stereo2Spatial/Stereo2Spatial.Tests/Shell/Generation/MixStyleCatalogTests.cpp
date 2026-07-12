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
