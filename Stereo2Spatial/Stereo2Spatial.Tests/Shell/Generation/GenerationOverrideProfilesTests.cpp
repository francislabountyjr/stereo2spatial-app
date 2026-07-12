#include "Shell/Generation/GenerationOverrideProfiles.h"

#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsStore.h"

#include <CppUnitTest.h>

#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
Stereo2Spatial::GenerationOverrideProfile MakeProfile(
    std::wstring name,
    std::wstring solverId = L"auto",
    int64_t const solverSteps = s2s::model::kDefaultInferenceSolverSteps,
    std::wstring mixStyleModeId = L"unconditioned")
{
    Stereo2Spatial::GenerationOverrideProfile profile;
    profile.name = std::move(name);
    profile.solverId = std::move(solverId);
    profile.solverSteps = solverSteps;
    profile.mixStyleModeId = std::move(mixStyleModeId);
    return profile;
}

class InMemoryProfileStorage
{
  public:
    [[nodiscard]]
    Stereo2Spatial::Detail::GenerationOverrideProfilePersistence::StorageAccess
    Access()
    {
        using Stereo2Spatial::Detail::GenerationOverrideProfilePersistence::StorageAccess;
        return StorageAccess{
            .exists =
                [this](std::wstring_view const key)
            {
                return m_values.contains(std::wstring(key));
            },
            .loadText =
                [this](std::wstring_view const key)
            {
                auto const found = m_values.find(std::wstring(key));
                return found != m_values.end() ? found->second : std::wstring{};
            },
            .saveText =
                [this](std::wstring_view const key, std::wstring_view const value)
            {
                if (m_failingSaveKey.has_value() &&
                    *m_failingSaveKey == key)
                {
                    throw std::runtime_error("Injected profile storage write failure.");
                }
                if (value.empty())
                {
                    m_values.erase(std::wstring(key));
                }
                else
                {
                    m_values.insert_or_assign(
                        std::wstring(key),
                        std::wstring(value));
                }
            },
            .clear =
                [this](std::wstring_view const key)
            {
                m_values.erase(std::wstring(key));
            },
        };
    }

    void SaveRaw(std::wstring_view const key, std::wstring_view const value)
    {
        if (value.empty())
        {
            m_values.erase(std::wstring(key));
        }
        else
        {
            m_values.insert_or_assign(std::wstring(key), std::wstring(value));
        }
    }

    [[nodiscard]] std::wstring LoadRaw(std::wstring_view const key) const
    {
        auto const found = m_values.find(std::wstring(key));
        return found != m_values.end() ? found->second : std::wstring{};
    }

    void ClearRaw(std::wstring_view const key)
    {
        m_values.erase(std::wstring(key));
    }

    void FailSavesFor(std::wstring key)
    {
        m_failingSaveKey = std::move(key);
    }

    void AllowSaves() noexcept
    {
        m_failingSaveKey.reset();
    }

  private:
    std::map<std::wstring, std::wstring, std::less<>> m_values;
    std::optional<std::wstring> m_failingSaveKey;
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(GenerationOverrideProfilesTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildAndInitialResolutionPreferLastCustomOverSettings)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()

                    BEGIN_TEST_METHOD_ATTRIBUTE(NormalizationOwnsPresetsAndClampsCustomValues)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                BEGIN_TEST_METHOD_ATTRIBUTE(QueueResolutionProjectsOnlyForCurrentCapability)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            BEGIN_TEST_METHOD_ATTRIBUTE(SavedProfileNamesUpsertAndDeleteCaseInsensitively)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        BEGIN_TEST_METHOD_ATTRIBUTE(SavedProfileNamesAndCollectionStayBounded)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(JsonRoundTripIsVersionedNormalizedAndDeterministic)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(MalformedJsonFallsBackWithoutPoisoningValidEntries)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(StorageUsesAStableVersionedApplicationKey)
                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(WorstCaseStoragePayloadStaysWithinPerValueBound)
                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(StorageManifestAndPayloadRejectInvalidData)
                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(FirstSaveMigratesLegacyStateIntoFirstCommittedBank)
                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(SavesAlternateBanksWithIncreasingGenerations)
                                                                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                        BEGIN_TEST_METHOD_ATTRIBUTE(CorruptNewestBankFallsBackToOlderCommittedBank)
                                                                                                                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(AnyBankedV2ArtifactPreventsStaleV1Resurrection)
                                                                                                                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ShrinkingStateCleansReusedBankPayloadSlots)
                                                                                                                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                                            BEGIN_TEST_METHOD_ATTRIBUTE(FailedManifestCommitPreservesPreviousBank)
                                                                                                                                                                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                                                                                                                                    END_TEST_METHOD_ATTRIBUTE()

                                                                                                                                                                                                        TEST_METHOD(BuildAndInitialResolutionPreferLastCustomOverSettings){
                                                                                                                                                                                                            ShellSettingsCoordinator settings;
Assert::IsTrue(settings.SetGenerationSolverId(L"heun"));
Assert::IsTrue(settings.SetGenerationSolverSteps(24.0));
Assert::IsTrue(settings.SetGenerationMixStyleModeId(L"cinematic"));

auto const built = BuildGenerationOverrideProfile(settings, L"  Current defaults  ");
Assert::AreEqual(L"Current defaults", built.name.c_str());
Assert::AreEqual(L"heun", built.solverId.c_str());
Assert::AreEqual(int64_t{24}, built.solverSteps);
Assert::AreEqual(L"cinematic", built.mixStyleModeId.c_str());
Assert::AreEqual(
    FindMixStylePreset(L"cinematic")->values[0],
    built.canonicalMixStyleValues[0],
    0.0001);

GenerationOverrideProfileState state;
auto initial = ResolveInitialGenerationOverrideProfile(state, settings);
Assert::AreEqual(L"heun", initial.solverId.c_str());
Assert::AreEqual(int64_t{24}, initial.solverSteps);
Assert::AreEqual(
    L"Current Settings",
    GenerationOverrideProfileSourceLabel(false).data());

auto lastCustom = MakeProfile(L" Last used ", L"not-a-solver", 999, L"custom");
lastCustom.canonicalMixStyleValues[0] = -2.0;
lastCustom.canonicalMixStyleValues[1] = 4.0;
state.lastCustom = std::move(lastCustom);

initial = ResolveInitialGenerationOverrideProfile(state, settings);
Assert::AreEqual(L"Last used", initial.name.c_str());
Assert::AreEqual(L"auto", initial.solverId.c_str());
Assert::AreEqual(int64_t{256}, initial.solverSteps);
Assert::AreEqual(L"custom", initial.mixStyleModeId.c_str());
Assert::AreEqual(0.0, initial.canonicalMixStyleValues[0], 0.0001);
Assert::AreEqual(1.0, initial.canonicalMixStyleValues[1], 0.0001);
Assert::AreEqual(
    L"Last confirmed overrides",
    GenerationOverrideProfileSourceLabel(true).data());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(NormalizationOwnsPresetsAndClampsCustomValues)
{
    auto preset = MakeProfile(L"  Film  ", L" midpoint-rk2 ", 0, L" CINEMATIC ");
    preset.canonicalMixStyleValues.fill(0.0);

    preset = NormalizeGenerationOverrideProfile(std::move(preset));
    Assert::AreEqual(L"Film", preset.name.c_str());
    Assert::AreEqual(L"midpoint_rk2", preset.solverId.c_str());
    Assert::AreEqual(int64_t{1}, preset.solverSteps);
    Assert::AreEqual(L"cinematic", preset.mixStyleModeId.c_str());

    auto const* appPreset = FindMixStylePreset(L"cinematic");
    Assert::IsNotNull(appPreset);
    for (size_t index = 0; index < preset.canonicalMixStyleValues.size(); ++index)
    {
        Assert::AreEqual(
            appPreset->values[index],
            preset.canonicalMixStyleValues[index],
            0.0001);
    }

    auto custom = MakeProfile(L"Custom", L"res6s", 32, L"custom");
    custom.canonicalMixStyleValues[0] =
        std::numeric_limits<double>::quiet_NaN();
    custom.canonicalMixStyleValues[1] = -0.25;
    custom.canonicalMixStyleValues[2] = 1.25;
    custom = NormalizeGenerationOverrideProfile(std::move(custom));
    Assert::AreEqual(0.5, custom.canonicalMixStyleValues[0], 0.0001);
    Assert::AreEqual(0.0, custom.canonicalMixStyleValues[1], 0.0001);
    Assert::AreEqual(1.0, custom.canonicalMixStyleValues[2], 0.0001);
}

TEST_METHOD(QueueResolutionProjectsOnlyForCurrentCapability)
{
    auto profile = MakeProfile(L"Direct", L"unipc", 18, L"custom");
    for (size_t index = 0; index < profile.canonicalMixStyleValues.size(); ++index)
    {
        profile.canonicalMixStyleValues[index] =
            static_cast<double>(index) / 12.0;
    }

    auto direct = ResolveGenerationQueueOverrides(
        profile,
        MixStyleSchema::DirectBinaural10);
    Assert::AreEqual(L"unipc", direct.solverId.c_str());
    Assert::AreEqual(int64_t{18}, direct.solverSteps);
    Assert::IsTrue(direct.mixStyle.has_value());
    Assert::AreEqual(size_t{10}, direct.mixStyle->size());
    Assert::AreEqual(0.0f, (*direct.mixStyle)[0], 0.0001f);
    Assert::AreEqual(7.0f / 12.0f, (*direct.mixStyle)[4], 0.0001f);
    Assert::AreEqual(1.0f, (*direct.mixStyle)[9], 0.0001f);
    Assert::AreEqual(L"Custom", direct.mixStyleLabel.c_str());

    auto speaker = ResolveGenerationQueueOverrides(
        profile,
        MixStyleSchema::SpeakerLayout13);
    Assert::IsTrue(speaker.mixStyle.has_value());
    Assert::AreEqual(size_t{13}, speaker.mixStyle->size());
    Assert::AreEqual(4.0f / 12.0f, (*speaker.mixStyle)[4], 0.0001f);

    auto unsupported = ResolveGenerationQueueOverrides(
        profile,
        MixStyleSchema::Unsupported);
    Assert::IsFalse(unsupported.mixStyle.has_value());
    Assert::IsTrue(unsupported.mixStyleLabel.empty());

    profile.mixStyleModeId = L"unconditioned";
    auto unconditioned = ResolveGenerationQueueOverrides(
        profile,
        MixStyleSchema::SpeakerLayout13);
    Assert::IsFalse(unconditioned.mixStyle.has_value());
    Assert::IsTrue(unconditioned.mixStyleLabel.empty());

    profile.mixStyleModeId = L"intimate";
    auto preset = ResolveGenerationQueueOverrides(
        profile,
        MixStyleSchema::DirectBinaural10);
    Assert::IsTrue(preset.mixStyle.has_value());
    Assert::AreEqual(L"Intimate", preset.mixStyleLabel.c_str());
    Assert::AreEqual(0.78f, (*preset.mixStyle)[0], 0.0001f);
}

TEST_METHOD(SavedProfileNamesUpsertAndDeleteCaseInsensitively)
{
    GenerationOverrideProfileState state;
    Assert::IsFalse(UpsertSavedGenerationOverrideProfile(
        state,
        MakeProfile(L"   ")));
    Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
        state,
        MakeProfile(L"  My profile  ", L"heun", 20)));
    Assert::AreEqual(size_t{1}, state.savedProfiles.size());
    Assert::AreEqual(L"My profile", state.savedProfiles[0].name.c_str());

    Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
        state,
        MakeProfile(L"my PROFILE", L"euler", 12)));
    Assert::AreEqual(size_t{1}, state.savedProfiles.size());
    Assert::AreEqual(L"my PROFILE", state.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"euler", state.savedProfiles[0].solverId.c_str());
    Assert::AreEqual(int64_t{12}, state.savedProfiles[0].solverSteps);

    Assert::IsFalse(DeleteSavedGenerationOverrideProfile(state, L"missing"));
    Assert::IsTrue(DeleteSavedGenerationOverrideProfile(state, L"  MY profile "));
    Assert::IsTrue(state.savedProfiles.empty());
    Assert::IsFalse(DeleteSavedGenerationOverrideProfile(state, L"  "));
}

TEST_METHOD(SavedProfileNamesAndCollectionStayBounded)
{
    auto longName = std::wstring(80, L'A');
    auto normalized = NormalizeGenerationOverrideProfile(
        MakeProfile(L"  " + longName + L"  "));
    Assert::AreEqual(kMaximumGenerationOverrideProfileNameLength, normalized.name.size());

    GenerationOverrideProfileState state;
    for (size_t index = 0; index < kMaximumSavedGenerationOverrideProfiles; ++index)
    {
        Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
            state,
            MakeProfile(L"Profile " + std::to_wstring(index), L"heun", 10)));
    }
    Assert::AreEqual(kMaximumSavedGenerationOverrideProfiles, state.savedProfiles.size());
    Assert::IsFalse(UpsertSavedGenerationOverrideProfile(
        state,
        MakeProfile(L"Overflow", L"euler", 8)));

    Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
        state,
        MakeProfile(L" PROFILE 0 ", L"euler", 8)));
    Assert::AreEqual(kMaximumSavedGenerationOverrideProfiles, state.savedProfiles.size());
    Assert::AreEqual(L"euler", state.savedProfiles[0].solverId.c_str());

    GenerationOverrideProfileState duplicateState;
    auto firstLongName = longName + L" first";
    auto secondLongName = longName + L" second";
    Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
        duplicateState,
        MakeProfile(firstLongName, L"heun", 20)));
    Assert::IsTrue(UpsertSavedGenerationOverrideProfile(
        duplicateState,
        MakeProfile(secondLongName, L"euler", 12)));
    Assert::AreEqual(size_t{1}, duplicateState.savedProfiles.size());
    Assert::AreEqual(L"euler", duplicateState.savedProfiles[0].solverId.c_str());
}

TEST_METHOD(JsonRoundTripIsVersionedNormalizedAndDeterministic)
{
    GenerationOverrideProfileState state;
    auto lastCustom = MakeProfile(L"  Last ", L" HEUN ", 22, L"custom");
    lastCustom.canonicalMixStyleValues[0] = 0.25;
    state.lastCustom = std::move(lastCustom);

    auto saved = MakeProfile(L"  Cin\u00E9ma ", L"res6s", 40, L"cinematic");
    saved.canonicalMixStyleValues.fill(0.0);
    state.savedProfiles.push_back(std::move(saved));
    state.savedProfiles.push_back(MakeProfile(L"cin\u00C9ma", L"euler", 14, L"intimate"));

    auto const first = SerializeGenerationOverrideProfileState(state);
    auto const second = SerializeGenerationOverrideProfileState(state);
    Assert::AreEqual(first.c_str(), second.c_str());
    Assert::IsTrue(first.find(L"\"version\":1") != std::wstring::npos);

    auto const restored = DeserializeGenerationOverrideProfileState(first);
    Assert::IsTrue(restored.lastCustom.has_value());
    Assert::AreEqual(L"Last", restored.lastCustom->name.c_str());
    Assert::AreEqual(L"heun", restored.lastCustom->solverId.c_str());
    Assert::AreEqual(0.25, restored.lastCustom->canonicalMixStyleValues[0], 0.0001);
    Assert::AreEqual(size_t{1}, restored.savedProfiles.size());
    Assert::AreEqual(L"cin\u00C9ma", restored.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"intimate", restored.savedProfiles[0].mixStyleModeId.c_str());
    Assert::AreEqual(
        FindMixStylePreset(L"intimate")->values[0],
        restored.savedProfiles[0].canonicalMixStyleValues[0],
        0.0001);
    Assert::AreEqual(
        first.c_str(),
        SerializeGenerationOverrideProfileState(restored).c_str());
}

TEST_METHOD(MalformedJsonFallsBackWithoutPoisoningValidEntries)
{
    Assert::IsTrue(
        DeserializeGenerationOverrideProfileState(L"{not json").savedProfiles.empty());
    Assert::IsTrue(
        DeserializeGenerationOverrideProfileState(
            LR"json({"version":2,"last_custom":null,"saved_profiles":[]})json")
            .savedProfiles.empty());
    Assert::IsTrue(
        DeserializeGenerationOverrideProfileState(
            LR"json({"version":1,"last_custom":"bad","saved_profiles":[]})json")
            .savedProfiles.empty());

    auto const recovered = DeserializeGenerationOverrideProfileState(
        LR"json({
                "version": 1,
                "last_custom": null,
                "saved_profiles": [
                    7,
                    {"name":"Bad values","canonical_mix_style_values":[0.5]},
                    {"name":"  Valid  ","solver_id":" HEUN ","solver_steps":999,"mix_style_mode_id":"wide-studio"},
                    {"name":"valid","solver_id":"euler","solver_steps":12,"mix_style_mode_id":"custom"}
                ]
            })json");
    Assert::IsFalse(recovered.lastCustom.has_value());
    Assert::AreEqual(size_t{1}, recovered.savedProfiles.size());
    Assert::AreEqual(L"valid", recovered.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"euler", recovered.savedProfiles[0].solverId.c_str());
    Assert::AreEqual(int64_t{12}, recovered.savedProfiles[0].solverSteps);
    Assert::AreEqual(L"custom", recovered.savedProfiles[0].mixStyleModeId.c_str());
}

TEST_METHOD(StorageUsesAStableVersionedApplicationKey)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    ShellSettingsStore store{L"profile.tests:: "};
    Assert::AreEqual(
        L"profile.tests.generation_override_profiles_v1",
        store.StorageKey(kGenerationOverrideProfilesStorageKey).c_str());
    Assert::IsTrue(
        kGenerationOverrideProfilesStorageKey.find(L"v1") != std::wstring_view::npos);
    Assert::AreEqual(
        L"profile.tests.generation_override_profiles_v2_a_manifest",
        store.StorageKey(StorageManifestKey(StorageBank::First)).c_str());
    Assert::AreEqual(
        L"profile.tests.generation_override_profiles_v2_b_manifest",
        store.StorageKey(StorageManifestKey(StorageBank::Second)).c_str());
    Assert::AreEqual(
        L"profile.tests.generation_override_profiles_v2_a_last_custom",
        store.StorageKey(StorageLastCustomKey(StorageBank::First)).c_str());
    Assert::AreEqual(
        L"profile.tests.generation_override_profiles_v2_b_profile_15",
        store.StorageKey(StorageSavedProfileKey(StorageBank::Second, 15)).c_str());
}

TEST_METHOD(WorstCaseStoragePayloadStaysWithinPerValueBound)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    auto makeMaximumProfile = [](wchar_t const uniqueCharacter)
    {
        auto name = std::wstring(
            kMaximumGenerationOverrideProfileNameLength,
            L'\u754C');
        name.front() = uniqueCharacter;
        auto profile = MakeProfile(
            std::move(name),
            L"midpoint_rk2",
            256,
            L"custom");
        for (size_t index = 0; index < profile.canonicalMixStyleValues.size(); ++index)
        {
            profile.canonicalMixStyleValues[index] = std::nextafter(
                static_cast<double>(index + 1) /
                    static_cast<double>(profile.canonicalMixStyleValues.size() + 1),
                1.0);
        }
        return profile;
    };

    GenerationOverrideProfileState state;
    state.lastCustom = makeMaximumProfile(L'Z');
    for (size_t index = 0; index < kMaximumSavedGenerationOverrideProfiles; ++index)
    {
        state.savedProfiles.push_back(makeMaximumProfile(
            static_cast<wchar_t>(L'A' + index)));
    }

    auto const payload = BuildStoragePayload(state);
    Assert::IsTrue(payload.serializedLastCustom.has_value());
    Assert::IsTrue(
        payload.serializedLastCustom->size() <= kStorageValueCharacterLimit);
    Assert::AreEqual(
        kMaximumSavedGenerationOverrideProfiles,
        payload.serializedSavedProfiles.size());
    for (auto const& serialized : payload.serializedSavedProfiles)
    {
        Assert::IsFalse(serialized.empty());
        Assert::IsTrue(serialized.size() <= kStorageValueCharacterLimit);
    }

    auto const manifestText = SerializeStorageManifest(StorageManifest{
        .generation = 42,
        .hasLastCustom = true,
        .savedProfileCount = payload.serializedSavedProfiles.size(),
    });
    Assert::IsTrue(manifestText.size() <= kStorageValueCharacterLimit);
    auto const manifest = DeserializeStorageManifest(manifestText);
    Assert::IsTrue(manifest.has_value());
    Assert::AreEqual(uint64_t{42}, manifest->generation);
    Assert::IsTrue(manifest->hasLastCustom);
    Assert::AreEqual(
        kMaximumSavedGenerationOverrideProfiles,
        manifest->savedProfileCount);

    auto const restored = DeserializeStoragePayload(payload);
    Assert::IsTrue(restored.has_value());
    Assert::IsTrue(restored->lastCustom.has_value());
    Assert::AreEqual(
        kMaximumSavedGenerationOverrideProfiles,
        restored->savedProfiles.size());
    for (auto const& profile : restored->savedProfiles)
    {
        Assert::AreEqual(
            kMaximumGenerationOverrideProfileNameLength,
            profile.name.size());
        Assert::AreEqual(L"midpoint_rk2", profile.solverId.c_str());
        Assert::AreEqual(int64_t{256}, profile.solverSteps);
        Assert::AreEqual(L"custom", profile.mixStyleModeId.c_str());
    }

    Assert::IsTrue(
        SerializeGenerationOverrideProfileState(state).size() >
        kStorageValueCharacterLimit);
}

TEST_METHOD(StorageManifestAndPayloadRejectInvalidData)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    Assert::IsFalse(
        DeserializeStorageManifest(
            LR"json({"version":2,"generation":1,"has_last_custom":false,"saved_profile_count":17})json")
            .has_value());
    Assert::IsFalse(
        DeserializeStorageManifest(
            LR"json({"version":2,"generation":0,"has_last_custom":false,"saved_profile_count":0})json")
            .has_value());
    Assert::IsFalse(
        DeserializeStorageManifest(
            LR"json({"version":2,"active_bank":"a","has_last_custom":false,"saved_profile_count":0})json")
            .has_value());
    Assert::IsFalse(
        DeserializeStorageManifest(
            std::wstring(kStorageValueCharacterLimit + 1, L'X'))
            .has_value());
    Assert::ExpectException<std::length_error>(
        []
        {
            static_cast<void>(SerializeStorageManifest(StorageManifest{
                .generation = 1,
                .savedProfileCount = kMaximumSavedGenerationOverrideProfiles + 1,
            }));
        });
    Assert::ExpectException<std::invalid_argument>(
        []
        {
            static_cast<void>(SerializeStorageManifest(StorageManifest{}));
        });

    GenerationOverrideProfileState state;
    state.savedProfiles.push_back(MakeProfile(L"Valid", L"heun", 24, L"custom"));
    auto const validPayload = BuildStoragePayload(state);

    auto corruptPayload = validPayload;
    corruptPayload.serializedSavedProfiles[0].clear();
    Assert::IsFalse(DeserializeStoragePayload(corruptPayload).has_value());

    corruptPayload = validPayload;
    corruptPayload.serializedSavedProfiles[0] =
        std::wstring(kStorageValueCharacterLimit + 1, L'X');
    Assert::IsFalse(DeserializeStoragePayload(corruptPayload).has_value());

    corruptPayload = validPayload;
    corruptPayload.serializedSavedProfiles.push_back(
        corruptPayload.serializedSavedProfiles.front());
    Assert::IsFalse(DeserializeStoragePayload(corruptPayload).has_value());
}

TEST_METHOD(FirstSaveMigratesLegacyStateIntoFirstCommittedBank)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState legacy;
    legacy.lastCustom = MakeProfile(L"Legacy last", L"heun", 27, L"custom");
    legacy.savedProfiles.push_back(
        MakeProfile(L"Legacy saved", L"euler", 31, L"intimate"));
    storage.SaveRaw(
        kGenerationOverrideProfilesStorageKey,
        SerializeGenerationOverrideProfileState(legacy));
    storage.SaveRaw(
        L"generation_override_profiles_v2_manifest",
        L"obsolete unshipped selector");

    auto const loadedLegacy = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::IsTrue(loadedLegacy.lastCustom.has_value());
    Assert::AreEqual(L"Legacy last", loadedLegacy.lastCustom->name.c_str());
    Assert::AreEqual(size_t{1}, loadedLegacy.savedProfiles.size());

    SaveGenerationOverrideProfileStateToStorage(access, loadedLegacy);

    auto const firstManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::First)));
    Assert::IsTrue(firstManifest.has_value());
    Assert::AreEqual(uint64_t{1}, firstManifest->generation);
    Assert::IsTrue(firstManifest->hasLastCustom);
    Assert::AreEqual(size_t{1}, firstManifest->savedProfileCount);
    Assert::IsTrue(
        storage.LoadRaw(StorageManifestKey(StorageBank::Second)).empty());
    Assert::IsTrue(
        storage.LoadRaw(L"generation_override_profiles_v2_manifest").empty());

    auto const migrated = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::IsTrue(migrated.lastCustom.has_value());
    Assert::AreEqual(L"Legacy last", migrated.lastCustom->name.c_str());
    Assert::AreEqual(size_t{1}, migrated.savedProfiles.size());
    Assert::AreEqual(L"Legacy saved", migrated.savedProfiles[0].name.c_str());
}

TEST_METHOD(SavesAlternateBanksWithIncreasingGenerations)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState firstState;
    firstState.savedProfiles.push_back(MakeProfile(L"First", L"heun", 11));
    SaveGenerationOverrideProfileStateToStorage(access, firstState);

    auto firstManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::First)));
    Assert::IsTrue(firstManifest.has_value());
    Assert::AreEqual(uint64_t{1}, firstManifest->generation);

    GenerationOverrideProfileState secondState;
    secondState.savedProfiles.push_back(MakeProfile(L"Second", L"euler", 22));
    SaveGenerationOverrideProfileStateToStorage(access, secondState);

    auto secondManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::Second)));
    Assert::IsTrue(secondManifest.has_value());
    Assert::AreEqual(uint64_t{2}, secondManifest->generation);
    firstManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::First)));
    Assert::AreEqual(uint64_t{1}, firstManifest->generation);

    GenerationOverrideProfileState thirdState;
    thirdState.savedProfiles.push_back(MakeProfile(L"Third", L"res6s", 33));
    SaveGenerationOverrideProfileStateToStorage(access, thirdState);

    firstManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::First)));
    secondManifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::Second)));
    Assert::IsTrue(firstManifest.has_value());
    Assert::IsTrue(secondManifest.has_value());
    Assert::AreEqual(uint64_t{3}, firstManifest->generation);
    Assert::AreEqual(uint64_t{2}, secondManifest->generation);

    auto const loaded = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::AreEqual(size_t{1}, loaded.savedProfiles.size());
    Assert::AreEqual(L"Third", loaded.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"res6s", loaded.savedProfiles[0].solverId.c_str());
}

TEST_METHOD(CorruptNewestBankFallsBackToOlderCommittedBank)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState older;
    older.savedProfiles.push_back(MakeProfile(L"Recover me", L"heun", 17));
    SaveGenerationOverrideProfileStateToStorage(access, older);

    GenerationOverrideProfileState newer;
    newer.savedProfiles.push_back(MakeProfile(L"Newest", L"euler", 29));
    SaveGenerationOverrideProfileStateToStorage(access, newer);
    storage.SaveRaw(
        StorageSavedProfileKey(StorageBank::Second, 0),
        L"{corrupt payload");

    GenerationOverrideProfileState staleLegacy;
    staleLegacy.savedProfiles.push_back(MakeProfile(L"Do not resurrect", L"auto", 5));
    storage.SaveRaw(
        kGenerationOverrideProfilesStorageKey,
        SerializeGenerationOverrideProfileState(staleLegacy));

    auto const recovered = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::AreEqual(size_t{1}, recovered.savedProfiles.size());
    Assert::AreEqual(L"Recover me", recovered.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"heun", recovered.savedProfiles[0].solverId.c_str());
    Assert::AreEqual(int64_t{17}, recovered.savedProfiles[0].solverSteps);
}

TEST_METHOD(AnyBankedV2ArtifactPreventsStaleV1Resurrection)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState staleLegacy;
    staleLegacy.savedProfiles.push_back(MakeProfile(L"Stale legacy", L"heun", 19));
    storage.SaveRaw(
        kGenerationOverrideProfilesStorageKey,
        SerializeGenerationOverrideProfileState(staleLegacy));

    storage.SaveRaw(StorageManifestKey(StorageBank::First), L"{bad manifest");
    auto loaded = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::IsFalse(loaded.lastCustom.has_value());
    Assert::IsTrue(loaded.savedProfiles.empty());

    storage.ClearRaw(StorageManifestKey(StorageBank::First));
    storage.SaveRaw(
        StorageSavedProfileKey(StorageBank::Second, 0),
        L"orphaned staged payload");
    loaded = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::IsFalse(loaded.lastCustom.has_value());
    Assert::IsTrue(loaded.savedProfiles.empty());
}

TEST_METHOD(ShrinkingStateCleansReusedBankPayloadSlots)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState first;
    first.lastCustom = MakeProfile(L"First last", L"heun", 20, L"custom");
    first.savedProfiles.push_back(MakeProfile(L"A0"));
    first.savedProfiles.push_back(MakeProfile(L"A1"));
    first.savedProfiles.push_back(MakeProfile(L"A2"));
    SaveGenerationOverrideProfileStateToStorage(access, first);

    GenerationOverrideProfileState second;
    second.lastCustom = MakeProfile(L"Second last", L"euler", 21, L"custom");
    second.savedProfiles.push_back(MakeProfile(L"B0"));
    second.savedProfiles.push_back(MakeProfile(L"B1"));
    SaveGenerationOverrideProfileStateToStorage(access, second);

    GenerationOverrideProfileState shrunk;
    shrunk.savedProfiles.push_back(MakeProfile(L"Only", L"res6s", 22));
    SaveGenerationOverrideProfileStateToStorage(access, shrunk);

    auto const manifest = DeserializeStorageManifest(
        storage.LoadRaw(StorageManifestKey(StorageBank::First)));
    Assert::IsTrue(manifest.has_value());
    Assert::AreEqual(uint64_t{3}, manifest->generation);
    Assert::IsFalse(manifest->hasLastCustom);
    Assert::AreEqual(size_t{1}, manifest->savedProfileCount);
    Assert::IsTrue(storage.LoadRaw(StorageLastCustomKey(StorageBank::First)).empty());
    Assert::IsFalse(
        storage.LoadRaw(StorageSavedProfileKey(StorageBank::First, 0)).empty());
    Assert::IsTrue(
        storage.LoadRaw(StorageSavedProfileKey(StorageBank::First, 1)).empty());
    Assert::IsTrue(
        storage.LoadRaw(StorageSavedProfileKey(StorageBank::First, 2)).empty());

    auto const loaded = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::IsFalse(loaded.lastCustom.has_value());
    Assert::AreEqual(size_t{1}, loaded.savedProfiles.size());
    Assert::AreEqual(L"Only", loaded.savedProfiles[0].name.c_str());
}

TEST_METHOD(FailedManifestCommitPreservesPreviousBank)
{
    using namespace Detail::GenerationOverrideProfilePersistence;

    InMemoryProfileStorage storage;
    auto const access = storage.Access();

    GenerationOverrideProfileState committed;
    committed.savedProfiles.push_back(MakeProfile(L"Committed", L"heun", 25));
    SaveGenerationOverrideProfileStateToStorage(access, committed);

    auto const secondManifestKey = StorageManifestKey(StorageBank::Second);
    storage.FailSavesFor(secondManifestKey);

    GenerationOverrideProfileState replacement;
    replacement.savedProfiles.push_back(MakeProfile(L"Uncommitted", L"euler", 41));
    Assert::ExpectException<std::runtime_error>(
        [&]
        {
            SaveGenerationOverrideProfileStateToStorage(access, replacement);
        });
    storage.AllowSaves();

    Assert::IsTrue(storage.LoadRaw(secondManifestKey).empty());
    auto const recovered = LoadGenerationOverrideProfileStateFromStorage(access);
    Assert::AreEqual(size_t{1}, recovered.savedProfiles.size());
    Assert::AreEqual(L"Committed", recovered.savedProfiles[0].name.c_str());
    Assert::AreEqual(L"heun", recovered.savedProfiles[0].solverId.c_str());
    Assert::AreEqual(int64_t{25}, recovered.savedProfiles[0].solverSteps);
}
}
;
} // namespace Stereo2Spatial::Tests
