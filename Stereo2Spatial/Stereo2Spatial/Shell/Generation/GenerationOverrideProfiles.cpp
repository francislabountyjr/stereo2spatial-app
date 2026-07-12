#include "Shell/Generation/GenerationOverrideProfiles.h"

#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsStore.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <limits>
#include <stdexcept>
#include <utility>

#include <Windows.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>

namespace
{
using Stereo2Spatial::GenerationOverrideProfile;
using Stereo2Spatial::GenerationOverrideProfileState;
using Stereo2Spatial::kCanonicalMixStyleControlCount;
using Stereo2Spatial::kMaximumGenerationOverrideProfileNameLength;
using Stereo2Spatial::kMaximumSavedGenerationOverrideProfiles;
namespace ProfilePersistence =
    Stereo2Spatial::Detail::GenerationOverrideProfilePersistence;

constexpr std::wstring_view kStorageValuePrefix =
    L"generation_override_profiles_v2_";
constexpr std::wstring_view kLegacyUnshippedGlobalManifestStorageKey =
    L"generation_override_profiles_v2_manifest";

std::wstring NormalizeName(std::wstring_view const value)
{
    auto first = value.begin();
    while (first != value.end() && std::iswspace(*first))
    {
        ++first;
    }

    auto last = value.end();
    while (last != first && std::iswspace(*(last - 1)))
    {
        --last;
    }

    auto normalized = std::wstring(first, last);
    if (normalized.size() > kMaximumGenerationOverrideProfileNameLength)
    {
        auto truncatedSize = kMaximumGenerationOverrideProfileNameLength;
        if (truncatedSize > 0 &&
            normalized[truncatedSize - 1] >= 0xD800 &&
            normalized[truncatedSize - 1] <= 0xDBFF &&
            normalized[truncatedSize] >= 0xDC00 &&
            normalized[truncatedSize] <= 0xDFFF)
        {
            --truncatedSize;
        }
        normalized.resize(truncatedSize);
        while (!normalized.empty() && std::iswspace(normalized.back()))
        {
            normalized.pop_back();
        }
    }
    return normalized;
}

bool NamesEqual(
    std::wstring_view const first,
    std::wstring_view const second)
{
    auto const normalizedFirst = NormalizeName(first);
    auto const normalizedSecond = NormalizeName(second);
    return ::CompareStringOrdinal(
               normalizedFirst.data(),
               static_cast<int>(normalizedFirst.size()),
               normalizedSecond.data(),
               static_cast<int>(normalizedSecond.size()),
               TRUE) == CSTR_EQUAL;
}

std::string WideToUtf8(std::wstring_view const value)
{
    return winrt::to_string(winrt::hstring(value));
}

std::wstring Utf8ToWide(std::string const& value)
{
    auto const converted = winrt::to_hstring(value);
    return std::wstring(converted.c_str(), converted.size());
}

bool TryReadText(
    nlohmann::json const& payload,
    char const* const key,
    std::wstring& value)
{
    auto const found = payload.find(key);
    if (found == payload.end())
    {
        return true;
    }
    if (!found->is_string())
    {
        return false;
    }

    value = Utf8ToWide(found->get<std::string>());
    return true;
}

bool TryReadProfile(
    nlohmann::json const& payload,
    GenerationOverrideProfile& profile)
{
    if (!payload.is_object() ||
        !TryReadText(payload, "name", profile.name) ||
        !TryReadText(payload, "solver_id", profile.solverId) ||
        !TryReadText(payload, "mix_style_mode_id", profile.mixStyleModeId))
    {
        return false;
    }

    if (auto const steps = payload.find("solver_steps"); steps != payload.end())
    {
        if (!steps->is_number())
        {
            return false;
        }
        profile.solverSteps = Stereo2Spatial::ShellSettingsCoordinator::ClampGenerationSolverSteps(
            steps->get<double>());
    }

    if (auto const values = payload.find("canonical_mix_style_values");
        values != payload.end())
    {
        if (!values->is_array() || values->size() != kCanonicalMixStyleControlCount)
        {
            return false;
        }

        for (size_t index = 0; index < profile.canonicalMixStyleValues.size(); ++index)
        {
            auto const& entry = (*values)[index];
            if (!entry.is_number())
            {
                return false;
            }
            profile.canonicalMixStyleValues[index] = entry.get<double>();
        }
    }

    profile = Stereo2Spatial::NormalizeGenerationOverrideProfile(std::move(profile));
    return true;
}

nlohmann::json SerializeProfile(GenerationOverrideProfile profile)
{
    profile = Stereo2Spatial::NormalizeGenerationOverrideProfile(std::move(profile));

    nlohmann::json payload;
    payload["name"] = WideToUtf8(profile.name);
    payload["solver_id"] = WideToUtf8(profile.solverId);
    payload["solver_steps"] = profile.solverSteps;
    payload["mix_style_mode_id"] = WideToUtf8(profile.mixStyleModeId);
    payload["canonical_mix_style_values"] = profile.canonicalMixStyleValues;
    return payload;
}

std::wstring MixStyleLabel(std::wstring_view const modeId)
{
    if (modeId == L"custom")
    {
        return L"Custom";
    }
    if (auto const* preset = Stereo2Spatial::FindMixStylePreset(modeId))
    {
        return std::wstring(preset->displayName);
    }
    return {};
}

std::wstring_view StorageBankId(ProfilePersistence::StorageBank const bank) noexcept
{
    return bank == ProfilePersistence::StorageBank::First ? L"a" : L"b";
}

std::wstring SerializeProfileForStorage(GenerationOverrideProfile const& profile)
{
    auto const serialized = Utf8ToWide(SerializeProfile(profile).dump());
    if (serialized.empty() ||
        serialized.size() > ProfilePersistence::kStorageValueCharacterLimit)
    {
        throw std::length_error(
            "Generation override profile exceeded the LocalSettings value bound.");
    }
    return serialized;
}

std::optional<GenerationOverrideProfile> DeserializeProfileFromStorage(
    std::wstring_view const serialized) noexcept
{
    if (serialized.empty() ||
        serialized.size() > ProfilePersistence::kStorageValueCharacterLimit)
    {
        return std::nullopt;
    }

    try
    {
        auto const payload = nlohmann::json::parse(WideToUtf8(serialized));
        GenerationOverrideProfile profile;
        if (!TryReadProfile(payload, profile))
        {
            return std::nullopt;
        }
        return profile;
    }
    catch (...)
    {
        return std::nullopt;
    }
}

std::optional<ProfilePersistence::StoragePayload> ReadStoragePayload(
    ProfilePersistence::StorageAccess const& storage,
    ProfilePersistence::StorageBank const bank,
    ProfilePersistence::StorageManifest const& manifest)
{
    ProfilePersistence::StoragePayload payload;
    if (manifest.hasLastCustom)
    {
        auto serialized = storage.loadText(ProfilePersistence::StorageLastCustomKey(bank));
        if (serialized.empty())
        {
            return std::nullopt;
        }
        payload.serializedLastCustom = std::move(serialized);
    }

    payload.serializedSavedProfiles.reserve(manifest.savedProfileCount);
    for (size_t index = 0; index < manifest.savedProfileCount; ++index)
    {
        auto serialized = storage.loadText(
            ProfilePersistence::StorageSavedProfileKey(bank, index));
        if (serialized.empty())
        {
            return std::nullopt;
        }
        payload.serializedSavedProfiles.push_back(std::move(serialized));
    }
    return payload;
}

void WriteStoragePayload(
    ProfilePersistence::StorageAccess const& storage,
    ProfilePersistence::StorageBank const bank,
    ProfilePersistence::StoragePayload const& payload)
{
    if (payload.serializedLastCustom.has_value())
    {
        storage.saveText(
            ProfilePersistence::StorageLastCustomKey(bank),
            *payload.serializedLastCustom);
    }
    else
    {
        storage.clear(ProfilePersistence::StorageLastCustomKey(bank));
    }

    for (size_t index = 0; index < kMaximumSavedGenerationOverrideProfiles; ++index)
    {
        auto const key = ProfilePersistence::StorageSavedProfileKey(bank, index);
        if (index < payload.serializedSavedProfiles.size())
        {
            storage.saveText(key, payload.serializedSavedProfiles[index]);
        }
        else
        {
            storage.clear(key);
        }
    }
}

struct StorageBankReadResult
{
    ProfilePersistence::StorageBank bank = ProfilePersistence::StorageBank::First;
    bool hasArtifact = false;
    std::optional<ProfilePersistence::StorageManifest> manifest;
    std::optional<GenerationOverrideProfileState> state;
};

StorageBankReadResult ReadStorageBank(
    ProfilePersistence::StorageAccess const& storage,
    ProfilePersistence::StorageBank const bank)
{
    StorageBankReadResult result{.bank = bank};
    auto const manifestKey = ProfilePersistence::StorageManifestKey(bank);
    result.hasArtifact = storage.exists(manifestKey);

    if (storage.exists(ProfilePersistence::StorageLastCustomKey(bank)))
    {
        result.hasArtifact = true;
    }
    for (size_t index = 0; index < kMaximumSavedGenerationOverrideProfiles; ++index)
    {
        if (storage.exists(ProfilePersistence::StorageSavedProfileKey(bank, index)))
        {
            result.hasArtifact = true;
        }
    }

    result.manifest = ProfilePersistence::DeserializeStorageManifest(
        storage.loadText(manifestKey));
    if (!result.manifest.has_value())
    {
        return result;
    }

    auto const payload = ReadStoragePayload(storage, bank, *result.manifest);
    if (payload.has_value())
    {
        result.state = ProfilePersistence::DeserializeStoragePayload(*payload);
    }
    return result;
}

StorageBankReadResult const* NewestValidStorageBank(
    StorageBankReadResult const& first,
    StorageBankReadResult const& second) noexcept
{
    auto const firstValid = first.manifest.has_value() && first.state.has_value();
    auto const secondValid = second.manifest.has_value() && second.state.has_value();
    if (!firstValid)
    {
        return secondValid ? &second : nullptr;
    }
    if (!secondValid)
    {
        return &first;
    }
    return second.manifest->generation > first.manifest->generation
               ? &second
               : &first;
}

ProfilePersistence::StorageAccess BuildShellSettingsStorageAccess(
    Stereo2Spatial::ShellSettingsStore const& store)
{
    return ProfilePersistence::StorageAccess{
        .exists =
            [&store](std::wstring_view const key)
        {
            auto const values = winrt::Windows::Storage::ApplicationData::Current()
                                    .LocalSettings()
                                    .Values();
            return values.HasKey(winrt::hstring{store.StorageKey(key)});
        },
        .loadText =
            [&store](std::wstring_view const key)
        {
            return store.LoadText(key);
        },
        .saveText =
            [&store](std::wstring_view const key, std::wstring_view const value)
        {
            store.SaveText(key, value);
        },
        .clear =
            [&store](std::wstring_view const key)
        {
            store.Clear(key);
        },
    };
}
} // namespace

namespace Stereo2Spatial
{
GenerationOverrideProfile NormalizeGenerationOverrideProfile(
    GenerationOverrideProfile profile)
{
    profile.name = NormalizeName(profile.name);
    profile.solverId = ShellSettingsCoordinator::NormalizeGenerationSolverId(profile.solverId);
    profile.solverSteps = ShellSettingsCoordinator::ClampGenerationSolverSteps(
        static_cast<double>(profile.solverSteps));
    profile.mixStyleModeId =
        ShellSettingsCoordinator::NormalizeGenerationMixStyleModeId(profile.mixStyleModeId);

    for (auto& value : profile.canonicalMixStyleValues)
    {
        value = ClampMixStyleControlValue(value);
    }
    if (auto const* preset = FindMixStylePreset(profile.mixStyleModeId))
    {
        profile.canonicalMixStyleValues = preset->values;
    }

    return profile;
}

GenerationOverrideProfileState NormalizeGenerationOverrideProfileState(
    GenerationOverrideProfileState state)
{
    GenerationOverrideProfileState normalized;
    if (state.lastCustom.has_value())
    {
        normalized.lastCustom = NormalizeGenerationOverrideProfile(
            std::move(*state.lastCustom));
    }

    normalized.savedProfiles.reserve(
        std::min(state.savedProfiles.size(), kMaximumSavedGenerationOverrideProfiles));
    for (auto& profile : state.savedProfiles)
    {
        static_cast<void>(UpsertSavedGenerationOverrideProfile(
            normalized,
            std::move(profile)));
    }
    return normalized;
}

GenerationOverrideProfile BuildGenerationOverrideProfile(
    ShellSettingsCoordinator const& settings,
    std::wstring_view const name)
{
    GenerationOverrideProfile profile;
    profile.name = std::wstring(name);
    profile.solverId = settings.GenerationSolverId();
    profile.solverSteps = settings.GenerationSolverSteps();
    profile.mixStyleModeId = settings.GenerationMixStyleModeId();
    profile.canonicalMixStyleValues = settings.GenerationMixStyleCanonicalValues();
    return NormalizeGenerationOverrideProfile(std::move(profile));
}

GenerationOverrideProfile ResolveInitialGenerationOverrideProfile(
    GenerationOverrideProfileState const& state,
    ShellSettingsCoordinator const& settings)
{
    return state.lastCustom.has_value()
               ? NormalizeGenerationOverrideProfile(*state.lastCustom)
               : BuildGenerationOverrideProfile(settings);
}

std::wstring_view GenerationOverrideProfileSourceLabel(
    bool const hasLastConfirmedOverrides) noexcept
{
    return hasLastConfirmedOverrides
               ? std::wstring_view{L"Last confirmed overrides"}
               : std::wstring_view{L"Current Settings"};
}

ResolvedGenerationQueueOverrides ResolveGenerationQueueOverrides(
    GenerationOverrideProfile const& profile,
    MixStyleSchema const schema)
{
    auto const normalized = NormalizeGenerationOverrideProfile(profile);

    ResolvedGenerationQueueOverrides resolved;
    resolved.solverId = normalized.solverId;
    resolved.solverSteps = normalized.solverSteps;

    if (normalized.mixStyleModeId == L"unconditioned")
    {
        return resolved;
    }

    auto projected = ProjectMixStyleValues(schema, normalized.canonicalMixStyleValues);
    if (projected.empty())
    {
        return resolved;
    }

    resolved.mixStyle = std::move(projected);
    resolved.mixStyleLabel = MixStyleLabel(normalized.mixStyleModeId);
    return resolved;
}

bool UpsertSavedGenerationOverrideProfile(
    GenerationOverrideProfileState& state,
    GenerationOverrideProfile profile)
{
    profile = NormalizeGenerationOverrideProfile(std::move(profile));
    if (profile.name.empty())
    {
        return false;
    }

    auto const found = std::find_if(
        state.savedProfiles.begin(),
        state.savedProfiles.end(),
        [&](GenerationOverrideProfile const& existing)
        {
            return NamesEqual(existing.name, profile.name);
        });
    if (found != state.savedProfiles.end())
    {
        *found = std::move(profile);
        return true;
    }

    if (state.savedProfiles.size() >= kMaximumSavedGenerationOverrideProfiles)
    {
        return false;
    }

    state.savedProfiles.push_back(std::move(profile));
    return true;
}

bool DeleteSavedGenerationOverrideProfile(
    GenerationOverrideProfileState& state,
    std::wstring_view const name)
{
    auto const normalizedName = NormalizeName(name);
    if (normalizedName.empty())
    {
        return false;
    }

    auto const found = std::find_if(
        state.savedProfiles.begin(),
        state.savedProfiles.end(),
        [&](GenerationOverrideProfile const& existing)
        {
            return NamesEqual(existing.name, normalizedName);
        });
    if (found == state.savedProfiles.end())
    {
        return false;
    }

    state.savedProfiles.erase(found);
    return true;
}

std::wstring SerializeGenerationOverrideProfileState(
    GenerationOverrideProfileState const& state)
{
    auto const normalized = NormalizeGenerationOverrideProfileState(state);

    nlohmann::json payload;
    payload["version"] = kGenerationOverrideProfileStateVersion;
    payload["last_custom"] = normalized.lastCustom.has_value()
                                 ? SerializeProfile(*normalized.lastCustom)
                                 : nlohmann::json(nullptr);
    payload["saved_profiles"] = nlohmann::json::array();
    for (auto const& profile : normalized.savedProfiles)
    {
        payload["saved_profiles"].push_back(SerializeProfile(profile));
    }

    return Utf8ToWide(payload.dump());
}

GenerationOverrideProfileState DeserializeGenerationOverrideProfileState(
    std::wstring_view const serialized) noexcept
{
    if (serialized.empty())
    {
        return {};
    }

    try
    {
        auto const payload = nlohmann::json::parse(WideToUtf8(serialized));
        if (!payload.is_object())
        {
            return {};
        }

        auto const version = payload.find("version");
        auto const savedProfiles = payload.find("saved_profiles");
        if (version == payload.end() ||
            !version->is_number_integer() ||
            version->get<int>() != kGenerationOverrideProfileStateVersion ||
            savedProfiles == payload.end() ||
            !savedProfiles->is_array())
        {
            return {};
        }

        GenerationOverrideProfileState state;
        if (auto const lastCustom = payload.find("last_custom");
            lastCustom != payload.end() && !lastCustom->is_null())
        {
            GenerationOverrideProfile parsed;
            if (!TryReadProfile(*lastCustom, parsed))
            {
                return {};
            }
            state.lastCustom = std::move(parsed);
        }

        for (auto const& entry : *savedProfiles)
        {
            GenerationOverrideProfile parsed;
            if (TryReadProfile(entry, parsed))
            {
                static_cast<void>(UpsertSavedGenerationOverrideProfile(
                    state,
                    std::move(parsed)));
            }
        }
        return state;
    }
    catch (...)
    {
        return {};
    }
}

namespace Detail::GenerationOverrideProfilePersistence
{
std::wstring StorageManifestKey(StorageBank const bank)
{
    return std::wstring(kStorageValuePrefix) + std::wstring(StorageBankId(bank)) +
           L"_manifest";
}

std::wstring StorageLastCustomKey(StorageBank const bank)
{
    return std::wstring(kStorageValuePrefix) + std::wstring(StorageBankId(bank)) +
           L"_last_custom";
}

std::wstring StorageSavedProfileKey(
    StorageBank const bank,
    size_t const index)
{
    return std::wstring(kStorageValuePrefix) + std::wstring(StorageBankId(bank)) +
           L"_profile_" + std::to_wstring(index);
}

StoragePayload BuildStoragePayload(
    GenerationOverrideProfileState const& state)
{
    auto const normalized = NormalizeGenerationOverrideProfileState(state);

    StoragePayload payload;
    if (normalized.lastCustom.has_value())
    {
        payload.serializedLastCustom = SerializeProfileForStorage(
            *normalized.lastCustom);
    }

    payload.serializedSavedProfiles.reserve(normalized.savedProfiles.size());
    for (auto const& profile : normalized.savedProfiles)
    {
        payload.serializedSavedProfiles.push_back(
            SerializeProfileForStorage(profile));
    }
    return payload;
}

std::optional<GenerationOverrideProfileState> DeserializeStoragePayload(
    StoragePayload const& payload) noexcept
{
    if (payload.serializedSavedProfiles.size() >
        kMaximumSavedGenerationOverrideProfiles)
    {
        return std::nullopt;
    }

    try
    {
        GenerationOverrideProfileState state;
        if (payload.serializedLastCustom.has_value())
        {
            auto profile = DeserializeProfileFromStorage(
                *payload.serializedLastCustom);
            if (!profile.has_value())
            {
                return std::nullopt;
            }
            state.lastCustom = std::move(*profile);
        }

        for (auto const& serialized : payload.serializedSavedProfiles)
        {
            auto profile = DeserializeProfileFromStorage(serialized);
            if (!profile.has_value() || profile->name.empty() ||
                !UpsertSavedGenerationOverrideProfile(state, std::move(*profile)))
            {
                return std::nullopt;
            }
        }

        if (state.savedProfiles.size() != payload.serializedSavedProfiles.size())
        {
            return std::nullopt;
        }
        return state;
    }
    catch (...)
    {
        return std::nullopt;
    }
}

std::wstring SerializeStorageManifest(StorageManifest const& manifest)
{
    if (manifest.generation == 0)
    {
        throw std::invalid_argument(
            "Generation override manifest generation must be positive.");
    }
    if (manifest.savedProfileCount > kMaximumSavedGenerationOverrideProfiles)
    {
        throw std::length_error(
            "Generation override manifest exceeded the saved-profile bound.");
    }

    nlohmann::json payload{
        {"version", kStorageManifestVersion},
        {"generation", manifest.generation},
        {"has_last_custom", manifest.hasLastCustom},
        {"saved_profile_count", manifest.savedProfileCount},
    };
    auto const serialized = Utf8ToWide(payload.dump());
    if (serialized.empty() || serialized.size() > kStorageValueCharacterLimit)
    {
        throw std::length_error(
            "Generation override manifest exceeded the LocalSettings value bound.");
    }
    return serialized;
}

std::optional<StorageManifest> DeserializeStorageManifest(
    std::wstring_view const serialized) noexcept
{
    if (serialized.empty() || serialized.size() > kStorageValueCharacterLimit)
    {
        return std::nullopt;
    }

    try
    {
        auto const payload = nlohmann::json::parse(WideToUtf8(serialized));
        if (!payload.is_object())
        {
            return std::nullopt;
        }

        auto const version = payload.find("version");
        auto const generation = payload.find("generation");
        auto const hasLastCustom = payload.find("has_last_custom");
        auto const savedProfileCount = payload.find("saved_profile_count");
        if (version == payload.end() || !version->is_number_integer() ||
            version->get<int>() != kStorageManifestVersion ||
            generation == payload.end() ||
            (!generation->is_number_integer() &&
             !generation->is_number_unsigned()) ||
            hasLastCustom == payload.end() || !hasLastCustom->is_boolean() ||
            savedProfileCount == payload.end() ||
            (!savedProfileCount->is_number_integer() &&
             !savedProfileCount->is_number_unsigned()))
        {
            return std::nullopt;
        }

        uint64_t generationValue = 0;
        if (generation->is_number_unsigned())
        {
            generationValue = generation->get<uint64_t>();
        }
        else
        {
            auto const signedGeneration = generation->get<int64_t>();
            if (signedGeneration <= 0)
            {
                return std::nullopt;
            }
            generationValue = static_cast<uint64_t>(signedGeneration);
        }
        if (generationValue == 0)
        {
            return std::nullopt;
        }

        uint64_t profileCount = 0;
        if (savedProfileCount->is_number_unsigned())
        {
            profileCount = savedProfileCount->get<uint64_t>();
        }
        else
        {
            auto const signedCount = savedProfileCount->get<int64_t>();
            if (signedCount < 0)
            {
                return std::nullopt;
            }
            profileCount = static_cast<uint64_t>(signedCount);
        }
        if (profileCount > kMaximumSavedGenerationOverrideProfiles)
        {
            return std::nullopt;
        }

        return StorageManifest{
            .generation = generationValue,
            .hasLastCustom = hasLastCustom->get<bool>(),
            .savedProfileCount = static_cast<size_t>(profileCount),
        };
    }
    catch (...)
    {
        return std::nullopt;
    }
}
} // namespace Detail::GenerationOverrideProfilePersistence

GenerationOverrideProfileState
Detail::GenerationOverrideProfilePersistence::LoadGenerationOverrideProfileStateFromStorage(
    StorageAccess const& storage)
{
    auto const first = ReadStorageBank(
        storage,
        ProfilePersistence::StorageBank::First);
    auto const second = ReadStorageBank(
        storage,
        ProfilePersistence::StorageBank::Second);
    if (auto const* committed = NewestValidStorageBank(first, second))
    {
        return *committed->state;
    }

    // Once any banked-v2 artifact exists, malformed or incomplete v2 state
    // fails closed. Falling back here could resurrect stale v1 preferences
    // after an interrupted migration or later corruption.
    if (first.hasArtifact || second.hasArtifact)
    {
        return {};
    }

    // Version 1 stored the complete document in one value. Keep reading it so
    // existing installs migrate naturally on their next successful save.
    return DeserializeGenerationOverrideProfileState(
        storage.loadText(kGenerationOverrideProfilesStorageKey));
}

void Detail::GenerationOverrideProfilePersistence::SaveGenerationOverrideProfileStateToStorage(
    StorageAccess const& storage,
    GenerationOverrideProfileState const& state)
{
    auto const payload = ProfilePersistence::BuildStoragePayload(state);
    auto const first = ReadStorageBank(
        storage,
        ProfilePersistence::StorageBank::First);
    auto const second = ReadStorageBank(
        storage,
        ProfilePersistence::StorageBank::Second);
    auto const* committed = NewestValidStorageBank(first, second);
    auto const targetBank = committed != nullptr &&
                                    committed->bank == ProfilePersistence::StorageBank::First
                                ? ProfilePersistence::StorageBank::Second
                                : ProfilePersistence::StorageBank::First;
    auto const currentGeneration =
        committed != nullptr ? committed->manifest->generation : uint64_t{0};
    if (currentGeneration == std::numeric_limits<uint64_t>::max())
    {
        throw std::overflow_error(
            "Generation override profile storage generation overflowed.");
    }
    auto const pendingManifest = ProfilePersistence::StorageManifest{
        .generation = currentGeneration + 1,
        .hasLastCustom = payload.serializedLastCustom.has_value(),
        .savedProfileCount = payload.serializedSavedProfiles.size(),
    };

    // Invalidate the inactive bank before touching its payload. Its new
    // manifest is the commit record and is written only after every bounded
    // payload value has been staged, cleaned up, and read back successfully.
    storage.clear(ProfilePersistence::StorageManifestKey(targetBank));
    WriteStoragePayload(storage, targetBank, payload);
    auto const stagedPayload = ReadStoragePayload(storage, targetBank, pendingManifest);
    if (!stagedPayload.has_value() ||
        stagedPayload->serializedLastCustom != payload.serializedLastCustom ||
        stagedPayload->serializedSavedProfiles != payload.serializedSavedProfiles ||
        !ProfilePersistence::DeserializeStoragePayload(*stagedPayload).has_value())
    {
        throw std::runtime_error(
            "Generation override profiles could not be verified after staging.");
    }

    auto const manifestKey = ProfilePersistence::StorageManifestKey(targetBank);
    auto const serializedManifest =
        ProfilePersistence::SerializeStorageManifest(pendingManifest);
    storage.saveText(manifestKey, serializedManifest);
    if (storage.loadText(manifestKey) != serializedManifest)
    {
        throw std::runtime_error(
            "Generation override profile manifest could not be verified after commit.");
    }

    // This global selector belonged to an unshipped v2 layout. Per-bank
    // manifests are authoritative; remove the obsolete selector opportunistically.
    try
    {
        storage.clear(kLegacyUnshippedGlobalManifestStorageKey);
    }
    catch (...)
    {
    }
}

GenerationOverrideProfileState LoadGenerationOverrideProfileState(
    ShellSettingsStore const& store)
{
    return ProfilePersistence::LoadGenerationOverrideProfileStateFromStorage(
        BuildShellSettingsStorageAccess(store));
}

void SaveGenerationOverrideProfileState(
    ShellSettingsStore const& store,
    GenerationOverrideProfileState const& state)
{
    ProfilePersistence::SaveGenerationOverrideProfileStateToStorage(
        BuildShellSettingsStorageAccess(store),
        state);
}
} // namespace Stereo2Spatial
