#include "Shell/Theme/ThemeWorkflow.h"

namespace Stereo2Spatial
{
ShellThemePersistedSettings LoadThemePersistedSettings(
    ShellSettingsStore const& settingsStore)
{
    ShellThemePersistedSettings settings;
    settings.presetId = settingsStore.LoadText(L"theme_preset_id");
    settings.customBasePresetId = settingsStore.LoadText(L"theme_custom_base_preset_id");
    settings.customColors.reserve(kEditableAppThemeRoleIds.size());
    for (auto const roleId : kEditableAppThemeRoleIds)
    {
        settings.customColors.push_back(ShellThemePersistedColor{
            .roleId = std::wstring{roleId},
            .hexValue = settingsStore.LoadText(
                std::wstring{L"theme_custom_"} + std::wstring(roleId)),
        });
    }

    return settings;
}

void SaveThemePersistedSettings(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator const& themeCoordinator)
{
    auto const settings = themeCoordinator.BuildPersistedSettings();
    settingsStore.SaveText(L"theme_preset_id", settings.presetId);
    settingsStore.SaveText(L"theme_custom_base_preset_id", settings.customBasePresetId);

    for (auto const& color : settings.customColors)
    {
        settingsStore.SaveText(
            std::wstring{L"theme_custom_"} + color.roleId,
            color.hexValue);
    }
}

ShellThemeStartupLoadResult LoadPersistedThemeWithRecovery(
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeLoadSettingsCallback const& loadSettings,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme)
{
    ShellThemeStartupLoadResult result;
    themeCoordinator.LoadPersistedTheme(
        loadSettings ? loadSettings() : ShellThemePersistedSettings{});

    if (applyTheme && !applyTheme(L"startup_theme_restore"))
    {
        themeCoordinator = ShellThemeCoordinator{};
        if (applyTheme(L"startup_theme_restore_recovery"))
        {
            if (persistTheme)
            {
                persistTheme(themeCoordinator);
            }
            result.recoveredWithDefaultTheme = true;
        }
    }

    return result;
}

ShellThemeStartupLoadResult LoadPersistedThemeWithRecovery(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeApplyCallback const& applyTheme)
{
    return LoadPersistedThemeWithRecovery(
        themeCoordinator,
        [&settingsStore]()
        {
            return LoadThemePersistedSettings(settingsStore);
        },
        [&settingsStore](ShellThemeCoordinator const& persistedThemeCoordinator)
        {
            SaveThemePersistedSettings(settingsStore, persistedThemeCoordinator);
        },
        applyTheme);
}

ShellThemeMutationResult ApplyThemePresetSelectionWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view const presetId,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme)
{
    ShellThemeMutationResult result;
    auto const previousTheme = themeCoordinator.Snapshot();
    if (!themeCoordinator.ApplyPresetSelection(presetId))
    {
        return result;
    }

    result.changed = true;
    if (!applyTheme || !applyTheme(L"theme_preset_change"))
    {
        themeCoordinator.RestoreSnapshot(previousTheme);
        if (applyTheme)
        {
            (void)applyTheme(L"theme_preset_change_rollback");
        }
        result.rolledBack = true;
        return result;
    }

    if (persistTheme)
    {
        persistTheme(themeCoordinator);
    }
    result.applied = true;
    result.presetId = themeCoordinator.PresetId();
    return result;
}

ShellThemeMutationResult ApplyCustomThemeColorWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view const roleId,
    winrt::Windows::UI::Color const& color,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme)
{
    ShellThemeMutationResult result;
    auto const previousTheme = themeCoordinator.Snapshot();
    if (!themeCoordinator.ApplyCustomColor(roleId, color))
    {
        return result;
    }

    result.changed = true;
    if (!applyTheme || !applyTheme(L"theme_color_update"))
    {
        themeCoordinator.RestoreSnapshot(previousTheme);
        if (applyTheme)
        {
            (void)applyTheme(L"theme_color_update_rollback");
        }
        result.rolledBack = true;
        return result;
    }

    if (persistTheme)
    {
        persistTheme(themeCoordinator);
    }
    result.applied = true;
    result.presetId = themeCoordinator.PresetId();
    return result;
}

ShellThemeMutationResult ResetCustomThemeToBasePresetWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme)
{
    ShellThemeMutationResult result;
    auto const previousTheme = themeCoordinator.Snapshot();
    auto const basePresetId = themeCoordinator.ResetCustomThemeToBasePreset();
    if (basePresetId.empty())
    {
        return result;
    }

    result.changed = true;
    result.basePresetId = basePresetId;
    if (!applyTheme || !applyTheme(L"theme_reset"))
    {
        themeCoordinator.RestoreSnapshot(previousTheme);
        if (applyTheme)
        {
            (void)applyTheme(L"theme_reset_rollback");
        }
        result.rolledBack = true;
        return result;
    }

    if (persistTheme)
    {
        persistTheme(themeCoordinator);
    }
    result.applied = true;
    result.presetId = themeCoordinator.PresetId();
    return result;
}

ShellThemeMutationResult ApplyThemePresetSelectionWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view const presetId,
    ShellThemeApplyCallback const& applyTheme)
{
    return ApplyThemePresetSelectionWithRollback(
        themeCoordinator,
        presetId,
        [&settingsStore](ShellThemeCoordinator const& persistedThemeCoordinator)
        {
            SaveThemePersistedSettings(settingsStore, persistedThemeCoordinator);
        },
        applyTheme);
}

ShellThemeMutationResult ApplyCustomThemeColorWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view const roleId,
    winrt::Windows::UI::Color const& color,
    ShellThemeApplyCallback const& applyTheme)
{
    return ApplyCustomThemeColorWithRollback(
        themeCoordinator,
        roleId,
        color,
        [&settingsStore](ShellThemeCoordinator const& persistedThemeCoordinator)
        {
            SaveThemePersistedSettings(settingsStore, persistedThemeCoordinator);
        },
        applyTheme);
}

ShellThemeMutationResult ResetCustomThemeToBasePresetWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeApplyCallback const& applyTheme)
{
    return ResetCustomThemeToBasePresetWithRollback(
        themeCoordinator,
        [&settingsStore](ShellThemeCoordinator const& persistedThemeCoordinator)
        {
            SaveThemePersistedSettings(settingsStore, persistedThemeCoordinator);
        },
        applyTheme);
}

ShellThemeMutationUiPlan BuildThemePresetMutationUiPlan(
    ShellThemeMutationResult const& result,
    bool const announceChange)
{
    ShellThemeMutationUiPlan plan;
    if (!result.changed)
    {
        return plan;
    }

    if (!result.applied)
    {
        if (result.rolledBack)
        {
            plan.raiseThemePropertyChanges = true;
            plan.actionSummary = L"Couldn't apply the requested theme. Restored the previous palette.";
        }
        return plan;
    }

    plan.raiseThemePropertyChanges = true;
    plan.themeProbeOperation = std::wstring{L"theme_preset_change"};
    if (announceChange)
    {
        plan.actionSummary =
            std::wstring{L"Applied the "} +
            AppThemePresetDisplayName(result.presetId) +
            L" theme.";
    }

    return plan;
}

ShellThemeMutationUiPlan BuildThemeColorMutationUiPlan(
    ShellThemeMutationResult const& result,
    std::wstring_view const roleId)
{
    ShellThemeMutationUiPlan plan;
    if (!result.changed)
    {
        return plan;
    }

    if (!result.applied)
    {
        if (result.rolledBack)
        {
            plan.raiseThemePropertyChanges = true;
            plan.actionSummary = L"Couldn't apply that theme color. Restored the previous palette.";
        }
        return plan;
    }

    plan.raiseThemePropertyChanges = true;
    plan.themeProbeOperation = std::wstring{L"theme_color_update:"} + std::wstring(roleId);
    return plan;
}

ShellThemeMutationUiPlan BuildThemeResetMutationUiPlan(
    ShellThemeMutationResult const& result)
{
    ShellThemeMutationUiPlan plan;
    if (!result.applied)
    {
        if (result.rolledBack)
        {
            plan.raiseThemePropertyChanges = true;
            plan.actionSummary = L"Couldn't reset the custom palette. Restored the previous palette.";
        }
        return plan;
    }

    plan.raiseThemePropertyChanges = true;
    plan.themeProbeOperation = std::wstring{L"theme_reset"};
    plan.actionSummary =
        std::wstring{L"Reset the custom palette back to "} +
        AppThemePresetDisplayName(result.basePresetId) +
        L".";
    return plan;
}

std::wstring BuildThemeVisualProbeDetails(
    ShellThemeVisualProbeSnapshot const& snapshot)
{
    return L"operation=" + snapshot.operation +
           L";preset=" + snapshot.presetId +
           L";strong=" + snapshot.strongColor +
           L";muted=" + snapshot.mutedColor +
           L";combo=" + snapshot.comboColor +
           L";toggle=" + snapshot.toggleColor +
           L";toggle_on_fill=" + snapshot.toggleOnFillColor +
           L";toggle_knob_on=" + snapshot.toggleKnobOnColor +
           L";search=" + snapshot.searchColor +
           L";titlebar=" + snapshot.titleBarColor +
           L";nav=" + snapshot.navigationColor +
           L";commandbar=" + snapshot.commandBarColor +
           L";seek_slider_value=" + snapshot.seekSliderValueColor +
           L";seek_slider_thumb=" + snapshot.seekSliderThumbColor +
           L";volume_slider_value=" + snapshot.volumeSliderValueColor +
           L";volume_slider_thumb=" + snapshot.volumeSliderThumbColor +
           L";holdouts=" + snapshot.holdouts +
           L";section=" + snapshot.sectionId +
           L";visible_tracks=" + std::to_wstring(snapshot.visibleTrackCount) +
           L";visible_queue=" + std::to_wstring(snapshot.visibleQueueCount) +
           L";visible_history=" + std::to_wstring(snapshot.visibleHistoryCount) +
           L";library_sample_text=" + snapshot.librarySampleText +
           L";library_sample_color=" + snapshot.librarySampleColor +
           L";queue_sample_text=" + snapshot.queueSampleText +
           L";queue_sample_color=" + snapshot.queueSampleColor +
           L";history_sample_text=" + snapshot.historySampleText +
           L";history_sample_color=" + snapshot.historySampleColor +
           L";palette_strong=" + snapshot.paletteStrongColor +
           L";palette_muted=" + snapshot.paletteMutedColor;
}
} // namespace Stereo2Spatial
