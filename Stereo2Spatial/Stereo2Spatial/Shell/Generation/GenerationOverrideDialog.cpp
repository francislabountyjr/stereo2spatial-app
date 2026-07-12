#include "pch.h"

#include "Shell/Generation/GenerationOverrideDialog.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Settings/SettingsStore.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <exception>
#include <optional>
#include <utility>

#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Automation;
using namespace Microsoft::UI::Xaml::Automation::Peers;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Controls::Primitives;

namespace
{
struct SamplerOption
{
    std::wstring_view id;
    std::wstring_view displayName;
};

constexpr std::array<SamplerOption, 6> kSamplerOptions{
    SamplerOption{L"auto", L"Model default"},
    SamplerOption{L"res6s", L"RES6S"},
    SamplerOption{L"heun", L"Heun"},
    SamplerOption{L"midpoint_rk2", L"Midpoint RK2"},
    SamplerOption{L"unipc", L"UniPC"},
    SamplerOption{L"euler", L"Euler"},
};

constexpr int32_t kUnconditionedMixStyleIndex = 0;

struct MixStyleSliderBinding
{
    size_t canonicalIndex = 0;
    Slider slider{nullptr};
    TextBlock valueText{nullptr};
};

struct GenerationOverrideDialogState
{
    GenerationOverrideDialogState(
        ::Stereo2Spatial::ShellSettingsStore storeValue,
        ::Stereo2Spatial::GenerationOverrideProfile initialProfile,
        ::Stereo2Spatial::GenerationOverrideProfileState stateValue,
        ::Stereo2Spatial::MixStyleSchema const schemaValue,
        std::shared_ptr<::Stereo2Spatial::GenerationOverrideDialogResult> resultValue)
        : store(std::move(storeValue)),
          hasLastConfirmedOverrides(stateValue.lastCustom.has_value()),
          profileState(::Stereo2Spatial::NormalizeGenerationOverrideProfileState(
              std::move(stateValue))),
          customProfile(::Stereo2Spatial::NormalizeGenerationOverrideProfile(
              std::move(initialProfile))),
          schema(schemaValue),
          result(std::move(resultValue))
    {
        customProfile.name.clear();
        draft = customProfile;
    }

    ::Stereo2Spatial::ShellSettingsStore store;
    bool hasLastConfirmedOverrides = false;
    ::Stereo2Spatial::GenerationOverrideProfileState profileState;
    ::Stereo2Spatial::GenerationOverrideProfile customProfile;
    ::Stereo2Spatial::GenerationOverrideProfile draft;
    ::Stereo2Spatial::MixStyleSchema schema = ::Stereo2Spatial::MixStyleSchema::Unsupported;
    std::shared_ptr<::Stereo2Spatial::GenerationOverrideDialogResult> result;

    ComboBox profileComboBox{nullptr};
    TextBox profileNameTextBox{nullptr};
    Button saveProfileButton{nullptr};
    Button deleteProfileButton{nullptr};
    TextBlock statusText{nullptr};

    ComboBox samplerComboBox{nullptr};
    NumberBox stepsNumberBox{nullptr};

    ComboBox mixStyleComboBox{nullptr};
    TextBlock mixStyleDescriptionText{nullptr};
    StackPanel mixStyleControlsPanel{nullptr};
    std::vector<MixStyleSliderBinding> mixStyleSliders;

    std::wstring activeSavedProfileName;
    bool suppressEvents = false;
};

bool IsConditionedMixStyle(std::wstring_view const modeId)
{
    return modeId != L"unconditioned";
}

bool SupportsMixStyle(::Stereo2Spatial::MixStyleSchema const schema)
{
    return schema == ::Stereo2Spatial::MixStyleSchema::DirectBinaural10 ||
           schema == ::Stereo2Spatial::MixStyleSchema::SpeakerLayout13;
}

std::wstring NormalizeProfileName(std::wstring_view const value)
{
    ::Stereo2Spatial::GenerationOverrideProfile profile;
    profile.name = std::wstring(value);
    return ::Stereo2Spatial::NormalizeGenerationOverrideProfile(
               std::move(profile))
        .name;
}

bool ProfileNamesEqual(
    std::wstring_view const left,
    std::wstring_view const right)
{
    auto const normalizedLeft = NormalizeProfileName(left);
    auto const normalizedRight = NormalizeProfileName(right);
    if (normalizedLeft.empty() || normalizedRight.empty())
    {
        return normalizedLeft.empty() && normalizedRight.empty();
    }

    return ::CompareStringOrdinal(
               normalizedLeft.data(),
               static_cast<int>(normalizedLeft.size()),
               normalizedRight.data(),
               static_cast<int>(normalizedRight.size()),
               TRUE) == CSTR_EQUAL;
}

std::optional<size_t> FindSavedProfileIndex(
    ::Stereo2Spatial::GenerationOverrideProfileState const& state,
    std::wstring_view const name)
{
    auto const normalizedName = NormalizeProfileName(name);
    if (normalizedName.empty())
    {
        return std::nullopt;
    }

    for (size_t index = 0; index < state.savedProfiles.size(); ++index)
    {
        if (ProfileNamesEqual(
                state.savedProfiles[index].name,
                normalizedName))
        {
            return index;
        }
    }
    return std::nullopt;
}

int32_t SamplerIndex(std::wstring_view const solverId)
{
    for (size_t index = 0; index < kSamplerOptions.size(); ++index)
    {
        if (kSamplerOptions[index].id == solverId)
        {
            return static_cast<int32_t>(index);
        }
    }
    return 0;
}

std::wstring_view SamplerIdForIndex(int32_t const index)
{
    return index >= 0 && static_cast<size_t>(index) < kSamplerOptions.size()
               ? kSamplerOptions[static_cast<size_t>(index)].id
               : std::wstring_view{L"auto"};
}

int32_t CustomMixStyleIndex()
{
    return static_cast<int32_t>(::Stereo2Spatial::MixStylePresets().size() + 1);
}

int32_t MixStyleIndex(std::wstring_view const modeId)
{
    auto const& presets = ::Stereo2Spatial::MixStylePresets();
    for (size_t index = 0; index < presets.size(); ++index)
    {
        if (presets[index].id == modeId)
        {
            return static_cast<int32_t>(index + 1);
        }
    }
    return modeId == L"custom" ? CustomMixStyleIndex() : kUnconditionedMixStyleIndex;
}

std::wstring MixStyleIdForIndex(int32_t const index)
{
    auto const& presets = ::Stereo2Spatial::MixStylePresets();
    if (index > 0 && static_cast<size_t>(index) <= presets.size())
    {
        return std::wstring(presets[static_cast<size_t>(index - 1)].id);
    }
    return index == CustomMixStyleIndex()
               ? std::wstring{L"custom"}
               : std::wstring{L"unconditioned"};
}

std::wstring FormatMixStyleValue(double const value)
{
    wchar_t buffer[16]{};
    _snwprintf_s(
        buffer,
        std::size(buffer),
        _TRUNCATE,
        L"%.2f",
        ::Stereo2Spatial::ClampMixStyleControlValue(value));
    return buffer;
}

TextBlock MakeTextBlock(
    std::wstring_view const text,
    double const fontSize = 0.0)
{
    TextBlock block;
    block.Text(hstring{text});
    block.TextWrapping(TextWrapping::WrapWholeWords);
    if (fontSize > 0.0)
    {
        block.FontSize(fontSize);
    }
    return block;
}

ComboBoxItem MakeComboBoxItem(std::wstring_view const text)
{
    ComboBoxItem item;
    item.Content(box_value(hstring{text}));
    return item;
}

void SetStatus(
    std::shared_ptr<GenerationOverrideDialogState> const& state,
    std::wstring_view const message)
{
    if (state->statusText)
    {
        state->statusText.Text(hstring{message});
    }
}

void LogLastUsedSettingsPersistenceWarning(std::wstring_view const details = {}) noexcept
{
    try
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"generation_overrides.last_used_persistence",
            L"Queueing continued after the app could not persist the last-used generation overrides.",
            details);
    }
    catch (...)
    {
    }
}

bool CommitExplicitSteps(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (state->draft.solverId == L"auto")
    {
        return true;
    }

    auto const value = state->stepsNumberBox.Value();
    if (!std::isfinite(value))
    {
        SetStatus(state, L"Enter a step count from 1 through 256.");
        return false;
    }

    state->draft.solverSteps = std::clamp<int64_t>(
        static_cast<int64_t>(std::llround(value)),
        1,
        256);
    return true;
}

void UpdateProfileActionState(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (!state->saveProfileButton || !state->profileNameTextBox)
    {
        return;
    }

    auto const typedName = std::wstring(state->profileNameTextBox.Text());
    auto const updatingSelected =
        !state->activeSavedProfileName.empty() &&
        ProfileNamesEqual(typedName, state->activeSavedProfileName);
    state->saveProfileButton.Content(box_value(
        updatingSelected ? L"Update preset" : L"Save preset"));
    state->deleteProfileButton.IsEnabled(
        !state->activeSavedProfileName.empty());
}

void UpdateMixStylePresentation(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (!SupportsMixStyle(state->schema))
    {
        if (state->mixStyleDescriptionText)
        {
            state->mixStyleDescriptionText.Text(
                IsConditionedMixStyle(state->draft.mixStyleModeId)
                    ? L"This model does not expose an app-recognized mix-style schema. "
                      L"The saved conditioning values are retained, but this queued run will be unconditioned."
                    : L"This model does not expose an app-recognized mix-style schema, so this queued run will be unconditioned.");
        }
        return;
    }

    auto const conditioned = IsConditionedMixStyle(state->draft.mixStyleModeId);
    state->mixStyleControlsPanel.Visibility(
        conditioned ? Visibility::Visible : Visibility::Collapsed);

    if (state->draft.mixStyleModeId == L"unconditioned")
    {
        state->mixStyleDescriptionText.Text(
            L"No mix-style conditioning vector will be sent to the selected model.");
    }
    else if (state->draft.mixStyleModeId == L"custom")
    {
        state->mixStyleDescriptionText.Text(
            L"Adjust the controls below. Moving any preset control creates a custom mix style.");
    }
    else if (auto const* preset =
                 ::Stereo2Spatial::FindMixStylePreset(state->draft.mixStyleModeId))
    {
        state->mixStyleDescriptionText.Text(hstring{preset->description});
    }

    for (auto const& binding : state->mixStyleSliders)
    {
        auto const value = state->draft.canonicalMixStyleValues[binding.canonicalIndex];
        binding.slider.Value(value);
        binding.valueText.Text(hstring{FormatMixStyleValue(value)});
    }
}

void ApplyDraftToControls(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    state->draft = ::Stereo2Spatial::NormalizeGenerationOverrideProfile(
        std::move(state->draft));

    state->suppressEvents = true;
    state->profileNameTextBox.Text(hstring{state->draft.name});
    state->samplerComboBox.SelectedIndex(SamplerIndex(state->draft.solverId));
    state->stepsNumberBox.Value(static_cast<double>(state->draft.solverSteps));
    state->stepsNumberBox.IsEnabled(state->draft.solverId != L"auto");
    if (SupportsMixStyle(state->schema))
    {
        state->mixStyleComboBox.SelectedIndex(MixStyleIndex(state->draft.mixStyleModeId));
    }
    UpdateMixStylePresentation(state);
    state->suppressEvents = false;

    UpdateProfileActionState(state);
}

void RefreshSavedProfileItems(
    std::shared_ptr<GenerationOverrideDialogState> const& state,
    std::wstring_view const selectedName = {})
{
    state->suppressEvents = true;
    state->profileComboBox.Items().Clear();
    state->profileComboBox.Items().Append(MakeComboBoxItem(
        ::Stereo2Spatial::GenerationOverrideProfileSourceLabel(
            state->hasLastConfirmedOverrides)));

    auto selectedIndex = 0;
    for (size_t index = 0; index < state->profileState.savedProfiles.size(); ++index)
    {
        auto const& profile = state->profileState.savedProfiles[index];
        state->profileComboBox.Items().Append(MakeComboBoxItem(profile.name));
        if (!selectedName.empty() && ProfileNamesEqual(profile.name, selectedName))
        {
            selectedIndex = static_cast<int32_t>(index + 1);
        }
    }
    state->profileComboBox.SelectedIndex(selectedIndex);
    state->suppressEvents = false;
}

void HandleSavedProfileSelection(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (state->suppressEvents)
    {
        return;
    }

    if (state->activeSavedProfileName.empty())
    {
        state->customProfile = state->draft;
        state->customProfile.name.clear();
    }

    auto const selectedIndex = state->profileComboBox.SelectedIndex();
    if (selectedIndex <= 0 ||
        static_cast<size_t>(selectedIndex) > state->profileState.savedProfiles.size())
    {
        state->activeSavedProfileName.clear();
        state->draft = state->customProfile;
    }
    else
    {
        state->draft = state->profileState.savedProfiles[static_cast<size_t>(selectedIndex - 1)];
        state->activeSavedProfileName = state->draft.name;
    }

    ApplyDraftToControls(state);
    SetStatus(state, L"");
}

void HandleSaveProfile(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (!CommitExplicitSteps(state))
    {
        return;
    }

    auto candidate = state->draft;
    candidate.name = std::wstring(state->profileNameTextBox.Text());
    candidate = ::Stereo2Spatial::NormalizeGenerationOverrideProfile(
        std::move(candidate));
    if (candidate.name.empty())
    {
        SetStatus(state, L"Enter a name before saving this preset.");
        return;
    }

    auto const collision = FindSavedProfileIndex(state->profileState, candidate.name);
    auto const selected = FindSavedProfileIndex(
        state->profileState,
        state->activeSavedProfileName);
    if (collision.has_value() && collision != selected)
    {
        SetStatus(
            state,
            L"A saved preset already uses that name. Select it to update it or choose another name.");
        return;
    }

    auto updatedState = state->profileState;
    if (!::Stereo2Spatial::UpsertSavedGenerationOverrideProfile(
            updatedState,
            candidate))
    {
        SetStatus(
            state,
            L"Preset names cannot be empty, and up to 16 presets can be saved. Delete one before saving another.");
        return;
    }

    try
    {
        ::Stereo2Spatial::SaveGenerationOverrideProfileState(
            state->store,
            updatedState);
    }
    catch (...)
    {
        SetStatus(state, L"The preset could not be saved. Try again.");
        return;
    }

    if (state->activeSavedProfileName.empty())
    {
        state->customProfile = candidate;
        state->customProfile.name.clear();
    }
    state->profileState = std::move(updatedState);
    state->draft = candidate;
    state->activeSavedProfileName = candidate.name;
    RefreshSavedProfileItems(state, candidate.name);
    ApplyDraftToControls(state);
    SetStatus(state, L"Saved preset \"" + candidate.name + L"\".");
}

void HandleDeleteProfile(
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    if (state->activeSavedProfileName.empty())
    {
        SetStatus(state, L"Select a saved preset before deleting it.");
        return;
    }

    auto const deletedName = state->activeSavedProfileName;
    auto updatedState = state->profileState;
    if (!::Stereo2Spatial::DeleteSavedGenerationOverrideProfile(
            updatedState,
            deletedName))
    {
        SetStatus(state, L"The selected preset is no longer available.");
        return;
    }

    try
    {
        ::Stereo2Spatial::SaveGenerationOverrideProfileState(
            state->store,
            updatedState);
    }
    catch (...)
    {
        SetStatus(state, L"The preset could not be deleted. Try again.");
        return;
    }

    state->profileState = std::move(updatedState);
    state->activeSavedProfileName.clear();
    state->draft = state->customProfile;
    RefreshSavedProfileItems(state);
    ApplyDraftToControls(state);
    SetStatus(state, L"Deleted preset \"" + deletedName + L"\".");
}

void BuildProfileSection(
    StackPanel const& root,
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    root.Children().Append(MakeTextBlock(L"Saved generation preset", 16.0));
    root.Children().Append(MakeTextBlock(
        L"Presets are stored by the app and apply sampler, step-count, and mix-style overrides to the currently selected model."));

    state->profileComboBox = ComboBox{};
    state->profileComboBox.Header(box_value(L"Preset"));
    state->profileComboBox.MinWidth(320.0);
    AutomationProperties::SetAutomationId(
        state->profileComboBox,
        L"GenerationOverrideProfileComboBox");
    AutomationProperties::SetName(
        state->profileComboBox,
        L"Saved generation preset");
    root.Children().Append(state->profileComboBox);

    state->profileNameTextBox = TextBox{};
    state->profileNameTextBox.Header(box_value(L"Preset name"));
    state->profileNameTextBox.PlaceholderText(L"Name this sampler, step-count, and mix-style preset");
    state->profileNameTextBox.MaxLength(
        static_cast<int32_t>(
            ::Stereo2Spatial::kMaximumGenerationOverrideProfileNameLength));
    AutomationProperties::SetAutomationId(
        state->profileNameTextBox,
        L"GenerationOverrideProfileNameTextBox");
    root.Children().Append(state->profileNameTextBox);

    StackPanel actions;
    actions.Orientation(Orientation::Horizontal);
    actions.Spacing(8.0);

    state->saveProfileButton = Button{};
    state->saveProfileButton.Content(box_value(L"Save preset"));
    AutomationProperties::SetAutomationId(
        state->saveProfileButton,
        L"GenerationOverrideSaveProfileButton");
    actions.Children().Append(state->saveProfileButton);

    state->deleteProfileButton = Button{};
    state->deleteProfileButton.Content(box_value(L"Delete preset"));
    state->deleteProfileButton.IsEnabled(false);
    AutomationProperties::SetAutomationId(
        state->deleteProfileButton,
        L"GenerationOverrideDeleteProfileButton");
    actions.Children().Append(state->deleteProfileButton);
    root.Children().Append(actions);

    state->statusText = MakeTextBlock(L"");
    state->statusText.MinHeight(20.0);
    AutomationProperties::SetAutomationId(
        state->statusText,
        L"GenerationOverrideDialogStatusText");
    AutomationProperties::SetLiveSetting(
        state->statusText,
        AutomationLiveSetting::Polite);
    root.Children().Append(state->statusText);

    auto const weak = std::weak_ptr<GenerationOverrideDialogState>{state};
    state->profileComboBox.SelectionChanged(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock())
            {
                HandleSavedProfileSelection(strong);
            }
        });
    state->profileNameTextBox.TextChanged(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock(); strong && !strong->suppressEvents)
            {
                strong->draft.name = std::wstring(strong->profileNameTextBox.Text());
                UpdateProfileActionState(strong);
                SetStatus(strong, L"");
            }
        });
    state->saveProfileButton.Click(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock())
            {
                HandleSaveProfile(strong);
            }
        });
    state->deleteProfileButton.Click(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock())
            {
                HandleDeleteProfile(strong);
            }
        });
}

void BuildSamplerSection(
    StackPanel const& root,
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    root.Children().Append(MakeTextBlock(L"Sampler", 16.0));
    root.Children().Append(MakeTextBlock(
        L"Model default uses the sampler and step count exported with the selected model."));

    state->samplerComboBox = ComboBox{};
    state->samplerComboBox.Header(box_value(L"Sampler"));
    state->samplerComboBox.MinWidth(280.0);
    for (auto const& option : kSamplerOptions)
    {
        state->samplerComboBox.Items().Append(
            MakeComboBoxItem(option.displayName));
    }
    AutomationProperties::SetAutomationId(
        state->samplerComboBox,
        L"GenerationOverrideSamplerComboBox");
    root.Children().Append(state->samplerComboBox);

    state->stepsNumberBox = NumberBox{};
    state->stepsNumberBox.Header(box_value(L"Steps (explicit sampler only)"));
    state->stepsNumberBox.Minimum(1.0);
    state->stepsNumberBox.Maximum(256.0);
    state->stepsNumberBox.SmallChange(1.0);
    state->stepsNumberBox.LargeChange(8.0);
    state->stepsNumberBox.SpinButtonPlacementMode(
        NumberBoxSpinButtonPlacementMode::Inline);
    state->stepsNumberBox.ValidationMode(
        NumberBoxValidationMode::InvalidInputOverwritten);
    AutomationProperties::SetAutomationId(
        state->stepsNumberBox,
        L"GenerationOverrideStepsNumberBox");
    root.Children().Append(state->stepsNumberBox);

    auto const weak = std::weak_ptr<GenerationOverrideDialogState>{state};
    state->samplerComboBox.SelectionChanged(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock(); strong && !strong->suppressEvents)
            {
                strong->draft.solverId = std::wstring(
                    SamplerIdForIndex(strong->samplerComboBox.SelectedIndex()));
                strong->stepsNumberBox.IsEnabled(strong->draft.solverId != L"auto");
                SetStatus(strong, L"");
            }
        });
    state->stepsNumberBox.ValueChanged(
        [weak](auto const&, NumberBoxValueChangedEventArgs const& args)
        {
            if (auto const strong = weak.lock();
                strong && !strong->suppressEvents && std::isfinite(args.NewValue()))
            {
                strong->draft.solverSteps = std::clamp<int64_t>(
                    static_cast<int64_t>(std::llround(args.NewValue())),
                    1,
                    256);
                SetStatus(strong, L"");
            }
        });
}

void BuildMixStyleSlider(
    StackPanel const& parent,
    std::shared_ptr<GenerationOverrideDialogState> const& state,
    ::Stereo2Spatial::MixStyleControlDefinition const& control)
{
    auto const canonicalIndex =
        ::Stereo2Spatial::FindCanonicalMixStyleControlIndex(control.id);
    if (!canonicalIndex.has_value())
    {
        return;
    }

    StackPanel group;
    group.Spacing(4.0);
    group.Margin(Thickness{0.0, 6.0, 0.0, 6.0});
    group.Children().Append(MakeTextBlock(control.displayName));
    group.Children().Append(MakeTextBlock(control.description));

    StackPanel valueRow;
    valueRow.Orientation(Orientation::Horizontal);
    valueRow.Spacing(10.0);

    Slider slider;
    slider.Width(430.0);
    slider.Minimum(0.0);
    slider.Maximum(1.0);
    slider.SmallChange(0.01);
    slider.StepFrequency(0.01);
    slider.Value(
        state->draft.canonicalMixStyleValues[*canonicalIndex]);
    auto const automationId =
        L"GenerationOverrideMixStyle_" + std::wstring(control.id) + L"_Slider";
    AutomationProperties::SetAutomationId(slider, hstring{automationId});
    AutomationProperties::SetName(slider, hstring{control.displayName});
    AutomationProperties::SetHelpText(slider, hstring{control.description});
    valueRow.Children().Append(slider);

    auto valueText = MakeTextBlock(FormatMixStyleValue(slider.Value()));
    valueText.Width(48.0);
    valueText.VerticalAlignment(VerticalAlignment::Center);
    valueRow.Children().Append(valueText);
    group.Children().Append(valueRow);
    parent.Children().Append(group);

    state->mixStyleSliders.push_back(MixStyleSliderBinding{
        .canonicalIndex = *canonicalIndex,
        .slider = slider,
        .valueText = valueText,
    });

    auto const weak = std::weak_ptr<GenerationOverrideDialogState>{state};
    slider.ValueChanged(
        [weak, canonicalIndex = *canonicalIndex](
            auto const&,
            RangeBaseValueChangedEventArgs const& args)
        {
            if (auto const strong = weak.lock(); strong && !strong->suppressEvents)
            {
                strong->draft.canonicalMixStyleValues[canonicalIndex] =
                    ::Stereo2Spatial::ClampMixStyleControlValue(args.NewValue());
                if (strong->draft.mixStyleModeId != L"custom")
                {
                    strong->draft.mixStyleModeId = L"custom";
                    strong->suppressEvents = true;
                    strong->mixStyleComboBox.SelectedIndex(CustomMixStyleIndex());
                    UpdateMixStylePresentation(strong);
                    strong->suppressEvents = false;
                }
                else
                {
                    for (auto const& binding : strong->mixStyleSliders)
                    {
                        if (binding.canonicalIndex == canonicalIndex)
                        {
                            binding.valueText.Text(hstring{
                                FormatMixStyleValue(args.NewValue())});
                            break;
                        }
                    }
                }
                SetStatus(strong, L"");
            }
        });
}

void BuildMixStyleSection(
    StackPanel const& root,
    std::shared_ptr<GenerationOverrideDialogState> const& state)
{
    root.Children().Append(MakeTextBlock(L"Mix style", 16.0));

    if (!SupportsMixStyle(state->schema))
    {
        state->mixStyleDescriptionText = MakeTextBlock(L"");
        AutomationProperties::SetAutomationId(
            state->mixStyleDescriptionText,
            L"GenerationOverrideMixStyleUnavailableText");
        root.Children().Append(state->mixStyleDescriptionText);
        return;
    }

    state->mixStyleComboBox = ComboBox{};
    state->mixStyleComboBox.Header(box_value(L"Mix style"));
    state->mixStyleComboBox.MinWidth(280.0);
    state->mixStyleComboBox.Items().Append(
        MakeComboBoxItem(L"Unconditioned (default)"));
    for (auto const& preset : ::Stereo2Spatial::MixStylePresets())
    {
        state->mixStyleComboBox.Items().Append(
            MakeComboBoxItem(preset.displayName));
    }
    state->mixStyleComboBox.Items().Append(MakeComboBoxItem(L"Custom"));
    AutomationProperties::SetAutomationId(
        state->mixStyleComboBox,
        L"GenerationOverrideMixStyleComboBox");
    root.Children().Append(state->mixStyleComboBox);

    state->mixStyleDescriptionText = MakeTextBlock(L"");
    AutomationProperties::SetAutomationId(
        state->mixStyleDescriptionText,
        L"GenerationOverrideMixStyleDescriptionText");
    root.Children().Append(state->mixStyleDescriptionText);

    state->mixStyleControlsPanel = StackPanel{};
    state->mixStyleControlsPanel.Spacing(2.0);
    AutomationProperties::SetAutomationId(
        state->mixStyleControlsPanel,
        L"GenerationOverrideMixStyleControlsPanel");
    for (auto const* control :
         ::Stereo2Spatial::MixStyleControlsForSchema(state->schema))
    {
        if (control != nullptr)
        {
            BuildMixStyleSlider(
                state->mixStyleControlsPanel,
                state,
                *control);
        }
    }
    root.Children().Append(state->mixStyleControlsPanel);

    auto const weak = std::weak_ptr<GenerationOverrideDialogState>{state};
    state->mixStyleComboBox.SelectionChanged(
        [weak](auto const&, auto const&)
        {
            if (auto const strong = weak.lock(); strong && !strong->suppressEvents)
            {
                strong->draft.mixStyleModeId = MixStyleIdForIndex(
                    strong->mixStyleComboBox.SelectedIndex());
                if (auto const* preset = ::Stereo2Spatial::FindMixStylePreset(
                        strong->draft.mixStyleModeId))
                {
                    strong->draft.canonicalMixStyleValues = preset->values;
                }

                strong->suppressEvents = true;
                UpdateMixStylePresentation(strong);
                strong->suppressEvents = false;
                SetStatus(strong, L"");
            }
        });
}
} // namespace

namespace Stereo2Spatial
{
IAsyncAction ShowGenerationOverrideDialogAsync(
    XamlRoot const& xamlRoot,
    ShellSettingsStore settingsStore,
    GenerationOverrideProfile initialProfile,
    GenerationOverrideProfileState profileState,
    MixStyleSchema const schema,
    hstring primaryButtonText,
    std::shared_ptr<GenerationOverrideDialogResult> result)
{
    if (!result)
    {
        co_return;
    }

    result->confirmed = false;
    result->overrides = {};
    if (!xamlRoot)
    {
        co_return;
    }

    auto state = std::make_shared<GenerationOverrideDialogState>(
        std::move(settingsStore),
        std::move(initialProfile),
        std::move(profileState),
        schema,
        result);

    StackPanel content;
    content.Spacing(10.0);
    content.MinWidth(540.0);
    AutomationProperties::SetAutomationId(
        content,
        L"GenerationOverrideDialogContent");
    content.Children().Append(MakeTextBlock(
        L"These choices apply only to this queue action. Global generation settings are not changed."));

    BuildProfileSection(content, state);
    BuildSamplerSection(content, state);
    BuildMixStyleSection(content, state);

    auto inheritedSettingsText = MakeTextBlock(
        L"Sampling order, seed, output policy, and device continue to use the current app settings.");
    AutomationProperties::SetAutomationId(
        inheritedSettingsText,
        L"GenerationOverrideInheritedSettingsText");
    content.Children().Append(inheritedSettingsText);

    RefreshSavedProfileItems(state);
    ApplyDraftToControls(state);

    ScrollViewer scrollViewer;
    scrollViewer.Content(content);
    scrollViewer.MaxHeight(660.0);
    scrollViewer.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
    scrollViewer.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
    AutomationProperties::SetAutomationId(
        scrollViewer,
        L"GenerationOverrideDialogScrollViewer");

    ContentDialog dialog;
    dialog.Title(box_value(L"Generation settings"));
    dialog.Content(scrollViewer);
    dialog.PrimaryButtonText(
        primaryButtonText.empty() ? hstring{L"Queue"} : primaryButtonText);
    dialog.CloseButtonText(L"Cancel");
    dialog.DefaultButton(ContentDialogButton::Primary);
    dialog.XamlRoot(xamlRoot);
    AutomationProperties::SetAutomationId(
        dialog,
        L"GenerationOverrideDialog");
    AutomationProperties::SetName(dialog, L"Generation settings");

    auto const weak = std::weak_ptr<GenerationOverrideDialogState>{state};
    auto const primaryToken = dialog.PrimaryButtonClick(
        [weak](ContentDialog const&, ContentDialogButtonClickEventArgs const& args)
        {
            auto const strong = weak.lock();
            if (!strong || !CommitExplicitSteps(strong))
            {
                args.Cancel(true);
                return;
            }

            auto queuedProfile = ::Stereo2Spatial::NormalizeGenerationOverrideProfile(
                strong->draft);
            queuedProfile.name.clear();

            strong->result->overrides =
                ::Stereo2Spatial::ResolveGenerationQueueOverrides(
                    queuedProfile,
                    strong->schema);
            strong->result->confirmed = true;

            auto updatedState = strong->profileState;
            updatedState.lastCustom = queuedProfile;
            // Remembering the last-used overrides is best-effort. The queue
            // result is already confirmed and remains valid if persistence fails.
            try
            {
                ::Stereo2Spatial::SaveGenerationOverrideProfileState(
                    strong->store,
                    updatedState);
            }
            catch (winrt::hresult_error const& error)
            {
                LogLastUsedSettingsPersistenceWarning(error.message().c_str());
            }
            catch (std::exception const& error)
            {
                auto const details = winrt::to_hstring(error.what());
                LogLastUsedSettingsPersistenceWarning(details.c_str());
            }
            catch (...)
            {
                LogLastUsedSettingsPersistenceWarning(L"Unknown native exception.");
            }

            strong->profileState = std::move(updatedState);
        });

    co_await dialog.ShowAsync();
    dialog.PrimaryButtonClick(primaryToken);
}
} // namespace Stereo2Spatial
