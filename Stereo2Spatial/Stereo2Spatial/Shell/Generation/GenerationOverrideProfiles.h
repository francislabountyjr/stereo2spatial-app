#pragma once

#include "Backend/Model/InferenceDefaults.h"
#include "Shell/Generation/MixStyleCatalog.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
class ShellSettingsCoordinator;
class ShellSettingsStore;

inline constexpr int kGenerationOverrideProfileStateVersion = 1;
inline constexpr size_t kMaximumSavedGenerationOverrideProfiles = 16;
inline constexpr size_t kMaximumGenerationOverrideProfileNameLength = 64;
inline constexpr std::wstring_view kGenerationOverrideProfilesStorageKey =
    L"generation_override_profiles_v1";

struct GenerationOverrideProfile
{
    std::wstring name;
    std::wstring solverId{L"auto"};
    int64_t solverSteps = s2s::model::kDefaultInferenceSolverSteps;
    std::wstring mixStyleModeId{L"unconditioned"};
    std::array<double, kCanonicalMixStyleControlCount> canonicalMixStyleValues =
        kDefaultCanonicalMixStyleValues;
};

struct GenerationOverrideProfileState
{
    std::optional<GenerationOverrideProfile> lastCustom;
    std::vector<GenerationOverrideProfile> savedProfiles;
};

struct ResolvedGenerationQueueOverrides
{
    std::wstring solverId{L"auto"};
    int64_t solverSteps = s2s::model::kDefaultInferenceSolverSteps;
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
};

// Normalization is app-owned. In particular, a named mix-style preset always
// resolves to the current MixStyleCatalog values instead of persisted values.
[[nodiscard]] GenerationOverrideProfile NormalizeGenerationOverrideProfile(
    GenerationOverrideProfile profile);
[[nodiscard]] GenerationOverrideProfileState NormalizeGenerationOverrideProfileState(
    GenerationOverrideProfileState state);

[[nodiscard]] GenerationOverrideProfile BuildGenerationOverrideProfile(
    ShellSettingsCoordinator const& settings,
    std::wstring_view name = {});
[[nodiscard]] GenerationOverrideProfile ResolveInitialGenerationOverrideProfile(
    GenerationOverrideProfileState const& state,
    ShellSettingsCoordinator const& settings);
[[nodiscard]] std::wstring_view GenerationOverrideProfileSourceLabel(
    bool hasLastConfirmedOverrides) noexcept;

// The caller supplies the currently selected model's app-recognized schema.
// This keeps profiles independent of model bundles and projects canonical
// values only when the selected model supports mix-style conditioning.
[[nodiscard]] ResolvedGenerationQueueOverrides ResolveGenerationQueueOverrides(
    GenerationOverrideProfile const& profile,
    MixStyleSchema schema);

// Saved-profile names are trimmed and compared case-insensitively. Upsert
// returns false only for an empty name or a new profile beyond the 16-profile
// limit. Replacing an existing profile succeeds even when the collection is full.
[[nodiscard]] bool UpsertSavedGenerationOverrideProfile(
    GenerationOverrideProfileState& state,
    GenerationOverrideProfile profile);
[[nodiscard]] bool DeleteSavedGenerationOverrideProfile(
    GenerationOverrideProfileState& state,
    std::wstring_view name);

[[nodiscard]] std::wstring SerializeGenerationOverrideProfileState(
    GenerationOverrideProfileState const& state);
[[nodiscard]] GenerationOverrideProfileState DeserializeGenerationOverrideProfileState(
    std::wstring_view serialized) noexcept;

[[nodiscard]] GenerationOverrideProfileState LoadGenerationOverrideProfileState(
    ShellSettingsStore const& store);
void SaveGenerationOverrideProfileState(
    ShellSettingsStore const& store,
    GenerationOverrideProfileState const& state);

namespace Detail::GenerationOverrideProfilePersistence
{
// ApplicationData.LocalSettings limits each value independently. Profile state
// is therefore committed to alternating banks as one bounded value per profile
// plus a per-bank manifest written last. A bank without a valid manifest and
// payload is never considered committed. 1,024 UTF-16 code units leave ample
// headroom below the platform value limit.
inline constexpr int kStorageManifestVersion = 2;
inline constexpr size_t kStorageValueCharacterLimit = 1024;

enum class StorageBank : uint8_t
{
    First,
    Second,
};

struct StorageManifest
{
    uint64_t generation = 0;
    bool hasLastCustom = false;
    size_t savedProfileCount = 0;
};

struct StoragePayload
{
    std::optional<std::wstring> serializedLastCustom;
    std::vector<std::wstring> serializedSavedProfiles;
};

// Internal key-value seam for deterministic testing of the bank commit
// protocol without requiring the native test host to have package identity.
// Production adapts ShellSettingsStore to these logical (unnamespaced) keys.
struct StorageAccess
{
    std::function<bool(std::wstring_view key)> exists;
    std::function<std::wstring(std::wstring_view key)> loadText;
    std::function<void(std::wstring_view key, std::wstring_view value)> saveText;
    std::function<void(std::wstring_view key)> clear;
};

[[nodiscard]] std::wstring StorageManifestKey(StorageBank bank);
[[nodiscard]] std::wstring StorageLastCustomKey(StorageBank bank);
[[nodiscard]] std::wstring StorageSavedProfileKey(
    StorageBank bank,
    size_t index);

[[nodiscard]] StoragePayload BuildStoragePayload(
    GenerationOverrideProfileState const& state);
[[nodiscard]] std::optional<GenerationOverrideProfileState> DeserializeStoragePayload(
    StoragePayload const& payload) noexcept;
[[nodiscard]] std::wstring SerializeStorageManifest(StorageManifest const& manifest);
[[nodiscard]] std::optional<StorageManifest> DeserializeStorageManifest(
    std::wstring_view serialized) noexcept;
[[nodiscard]] GenerationOverrideProfileState LoadGenerationOverrideProfileStateFromStorage(
    StorageAccess const& storage);
void SaveGenerationOverrideProfileStateToStorage(
    StorageAccess const& storage,
    GenerationOverrideProfileState const& state);
} // namespace Detail::GenerationOverrideProfilePersistence
} // namespace Stereo2Spatial
