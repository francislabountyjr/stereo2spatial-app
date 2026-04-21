#include "pch.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"

namespace
{
constexpr std::wstring_view kThemePropertyNames[] = {
    L"IsCustomThemeActive",
    L"CanResetCustomTheme",
    L"ThemePresetSelectionIndex",
    L"ThemeInkColor",
    L"ThemeSurfaceColor",
    L"ThemeSurfaceRaisedColor",
    L"ThemeSurfaceQuietColor",
    L"ThemeAccentColor",
    L"ThemeAccentSoftColor",
    L"ThemeTextStrongColor",
    L"ThemeTextMutedColor",
    L"ThemeBorderToneColor",
    L"ThemeInkHex",
    L"ThemeSurfaceHex",
    L"ThemeSurfaceRaisedHex",
    L"ThemeSurfaceQuietHex",
    L"ThemeAccentHex",
    L"ThemeAccentSoftHex",
    L"ThemeTextStrongHex",
    L"ThemeTextMutedHex",
    L"ThemeBorderToneHex",
};

void RaiseThemePropertyChanges(
    ::Stereo2Spatial::ShellThemeInteractionContext const& context)
{
    if (!context.raisePropertyChanged)
    {
        return;
    }

    for (auto const propertyName : kThemePropertyNames)
    {
        context.raisePropertyChanged(propertyName);
    }
}

void ApplyThemeMutationUiPlan(
    ::Stereo2Spatial::ShellThemeInteractionContext const& context,
    ::Stereo2Spatial::ShellThemeMutationUiPlan const& uiPlan)
{
    if (uiPlan.raiseThemePropertyChanges)
    {
        RaiseThemePropertyChanges(context);
    }
    if (uiPlan.themeProbeOperation.has_value() && context.queueThemeVisualProbe)
    {
        context.queueThemeVisualProbe(*uiPlan.themeProbeOperation);
    }
    if (!uiPlan.actionSummary.empty() && context.updateActionSummary)
    {
        context.updateActionSummary(uiPlan.actionSummary);
    }
}

[[nodiscard]] ::Stereo2Spatial::ShellThemeMutationResult ApplyThemePresetSelectionMutation(
    ::Stereo2Spatial::ShellThemeInteractionContext const& context,
    std::wstring_view const presetId)
{
    if (context.themeCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyThemePresetSelectionWithRollback(
                     *context.settingsStore,
                     *context.themeCoordinator,
                     presetId,
                     context.tryApplyThemeResources)
               : ::Stereo2Spatial::ApplyThemePresetSelectionWithRollback(
                     *context.themeCoordinator,
                     presetId,
                     context.persistTheme,
                     context.tryApplyThemeResources);
}

[[nodiscard]] ::Stereo2Spatial::ShellThemeMutationResult ApplyThemeColorMutation(
    ::Stereo2Spatial::ShellThemeInteractionContext const& context,
    std::wstring_view const roleId,
    winrt::Windows::UI::Color const& color)
{
    if (context.themeCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyCustomThemeColorWithRollback(
                     *context.settingsStore,
                     *context.themeCoordinator,
                     roleId,
                     color,
                     context.tryApplyThemeResources)
               : ::Stereo2Spatial::ApplyCustomThemeColorWithRollback(
                     *context.themeCoordinator,
                     roleId,
                     color,
                     context.persistTheme,
                     context.tryApplyThemeResources);
}

[[nodiscard]] ::Stereo2Spatial::ShellThemeMutationResult ApplyThemeResetMutation(
    ::Stereo2Spatial::ShellThemeInteractionContext const& context)
{
    if (context.themeCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ResetCustomThemeToBasePresetWithRollback(
                     *context.settingsStore,
                     *context.themeCoordinator,
                     context.tryApplyThemeResources)
               : ::Stereo2Spatial::ResetCustomThemeToBasePresetWithRollback(
                     *context.themeCoordinator,
                     context.persistTheme,
                     context.tryApplyThemeResources);
}
} // namespace

namespace Stereo2Spatial
{
std::optional<std::wstring> HandleThemePresetSelectionChanged(
    ShellThemeInteractionState& state,
    std::wstring_view const presetId,
    bool const isDropDownOpen)
{
    if (presetId.empty())
    {
        return std::nullopt;
    }

    if (isDropDownOpen)
    {
        state.pendingPresetId = std::wstring{presetId};
        return std::nullopt;
    }

    state.pendingPresetId.clear();
    return std::wstring{presetId};
}

std::optional<std::wstring> TakePendingThemePresetSelection(
    ShellThemeInteractionState& state)
{
    if (state.pendingPresetId.empty())
    {
        return std::nullopt;
    }

    auto pendingPresetId = std::move(state.pendingPresetId);
    state.pendingPresetId.clear();
    return pendingPresetId;
}

void ExecuteLoadPersistedThemeInteraction(
    ShellThemeInteractionContext const& context)
{
    if (context.themeCoordinator == nullptr)
    {
        return;
    }

    auto const result = context.settingsStore != nullptr
                            ? LoadPersistedThemeWithRecovery(
                                  *context.settingsStore,
                                  *context.themeCoordinator,
                                  context.tryApplyThemeResources)
                            : LoadPersistedThemeWithRecovery(
                                  *context.themeCoordinator,
                                  context.loadThemeSettings,
                                  context.persistTheme,
                                  context.tryApplyThemeResources);
    if (result.recoveredWithDefaultTheme && context.logDiagnosticsWarning)
    {
        context.logDiagnosticsWarning(
            L"shell.theme.recovered",
            L"Recovered from an invalid persisted theme by restoring the default palette.",
            std::wstring{L"preset="} + context.themeCoordinator->PresetId());
    }
}

void ExecuteThemePresetSelectionInteraction(
    ShellThemeInteractionContext const& context,
    std::wstring_view const presetId,
    bool const announceChange)
{
    ApplyThemeMutationUiPlan(
        context,
        BuildThemePresetMutationUiPlan(
            ApplyThemePresetSelectionMutation(context, presetId),
            announceChange));
}

void ExecuteThemeColorInteraction(
    ShellThemeInteractionContext const& context,
    std::wstring_view const roleId,
    winrt::Windows::UI::Color const& color)
{
    ApplyThemeMutationUiPlan(
        context,
        BuildThemeColorMutationUiPlan(
            ApplyThemeColorMutation(context, roleId, color),
            roleId));
}

void ExecuteResetCustomThemeInteraction(
    ShellThemeInteractionContext const& context)
{
    ApplyThemeMutationUiPlan(
        context,
        BuildThemeResetMutationUiPlan(
            ApplyThemeResetMutation(context)));
}
} // namespace Stereo2Spatial
