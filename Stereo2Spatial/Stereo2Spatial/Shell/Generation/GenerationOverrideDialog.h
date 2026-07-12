#pragma once

#include "Shell/Generation/GenerationOverrideProfiles.h"

#include <memory>

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>

namespace Stereo2Spatial
{
class ShellSettingsStore;

struct GenerationOverrideDialogResult
{
    bool confirmed = false;
    ResolvedGenerationQueueOverrides overrides;
};

winrt::Windows::Foundation::IAsyncAction ShowGenerationOverrideDialogAsync(
    winrt::Microsoft::UI::Xaml::XamlRoot const& xamlRoot,
    ShellSettingsStore settingsStore,
    GenerationOverrideProfile initialProfile,
    GenerationOverrideProfileState profileState,
    MixStyleSchema schema,
    winrt::hstring primaryButtonText,
    std::shared_ptr<GenerationOverrideDialogResult> result);
} // namespace Stereo2Spatial
