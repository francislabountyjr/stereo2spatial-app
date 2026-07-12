#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Generation/GenerationOverrideDialog.h"
#include "Shell/Generation/GenerationOverrideProfiles.h"
#include "Shell/Library/LibraryQueueCommands.h"

#include <algorithm>
#include <exception>
#include <memory>
#include <string>
#include <vector>

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
struct GenerationOverrideTrackPolicySnapshot
{
    int64_t trackId = 0;
    std::wstring sourcePath;
    bool hasSpatial = false;
    bool hasBinaural = false;
    bool canQueueGeneration = false;
    std::wstring queueActionLabel;
};

::Stereo2Spatial::MixStyleSchema ResolveSelectedModelMixStyleSchema(
    winrt::Stereo2Spatial::ModelInventoryItem const& model)
{
    if (!model || !model.HasCapabilities())
    {
        return ::Stereo2Spatial::MixStyleSchema::Unsupported;
    }

    auto const architecture =
        model.Architecture() == winrt::Stereo2Spatial::ModelArchitecture::Waveform
            ? s2s::model::SpatialModelArchitecture::Waveform
            : s2s::model::SpatialModelArchitecture::LegacyVae;
    auto const outputMode =
        model.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
            ? s2s::model::SpatialOutputMode::DirectBinaural
            : s2s::model::SpatialOutputMode::SpeakerLayout;
    return ::Stereo2Spatial::ResolveMixStyleSchema(
        architecture,
        outputMode,
        model.TargetChannels(),
        model.MixStyleDim());
}

::Stereo2Spatial::ShellViewProjectionOptions ResolveGenerationOverrideProjectionOptions(
    winrt::Stereo2Spatial::ModelInventoryItem const& model,
    ::Stereo2Spatial::ShellSettingsCoordinator const& settings)
{
    ::Stereo2Spatial::ShellViewProjectionOptions options;
    options.autoDeleteSpatialArtifactEnabled =
        settings.AutoDeleteSpatialArtifactEnabled();
    options.autoSkipBinauralArtifactEnabled =
        settings.AutoSkipBinauralArtifactEnabled();
    if (model &&
        model.HasCapabilities() &&
        model.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural)
    {
        options.outputMode = s2s::model::SpatialOutputMode::DirectBinaural;
    }
    return options;
}

std::optional<std::vector<GenerationOverrideTrackPolicySnapshot>>
CaptureGenerationOverrideTrackPolicies(
    std::vector<int64_t> const& targetTrackIds,
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& tracks,
    ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions)
{
    std::vector<GenerationOverrideTrackPolicySnapshot> policies;
    policies.reserve(targetTrackIds.size());
    for (auto const targetTrackId : targetTrackIds)
    {
        auto const track = std::find_if(
            tracks.begin(),
            tracks.end(),
            [targetTrackId](::Stereo2Spatial::LibraryTrackSnapshot const& candidate)
            {
                return candidate.trackId == targetTrackId;
            });
        if (track == tracks.end())
        {
            return std::nullopt;
        }

        auto const projectedTrack = ::Stereo2Spatial::ApplyLibraryTrackProjectionPolicy(
            *track,
            projectionOptions);

        policies.push_back(GenerationOverrideTrackPolicySnapshot{
            .trackId = projectedTrack.trackId,
            .sourcePath = projectedTrack.pathText,
            .hasSpatial = projectedTrack.hasSpatial,
            .hasBinaural = projectedTrack.hasBinaural,
            .canQueueGeneration = projectedTrack.canQueueGeneration,
            .queueActionLabel = projectedTrack.queueActionLabel,
        });
    }
    return policies;
}

bool GenerationOverrideTrackPoliciesMatch(
    std::vector<GenerationOverrideTrackPolicySnapshot> const& frozenPolicies,
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& tracks,
    ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions)
{
    return std::all_of(
        frozenPolicies.begin(),
        frozenPolicies.end(),
        [&](GenerationOverrideTrackPolicySnapshot const& frozen)
        {
            auto const current = std::find_if(
                tracks.begin(),
                tracks.end(),
                [&](::Stereo2Spatial::LibraryTrackSnapshot const& candidate)
                {
                    return candidate.trackId == frozen.trackId;
                });
            if (current == tracks.end())
            {
                return false;
            }

            auto const projectedCurrent =
                ::Stereo2Spatial::ApplyLibraryTrackProjectionPolicy(
                    *current,
                    projectionOptions);
            return projectedCurrent.pathText == frozen.sourcePath &&
                   projectedCurrent.hasSpatial == frozen.hasSpatial &&
                   projectedCurrent.hasBinaural == frozen.hasBinaural &&
                   projectedCurrent.canQueueGeneration == frozen.canQueueGeneration &&
                   projectedCurrent.queueActionLabel == frozen.queueActionLabel;
        });
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
IAsyncAction ShellView::QueueWithGenerationOverridesAsync(
    std::optional<int64_t> const trackId)
{
    if (m_generationOverrideDialogInFlight)
    {
        UpdateActionSummary(L"Generation settings are already open.");
        co_return;
    }

    m_generationOverrideDialogInFlight = true;
    try
    {
        auto const selectedModel = m_generationAssetsDomainState.selectedModel;
        auto const selectedModelDetails =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(selectedModel);
        if (!selectedModel ||
            !selectedModel.HasCapabilities() ||
            !selectedModelDetails.has_value() ||
            !::Stereo2Spatial::IsValidatedModelBundleStatus(selectedModelDetails->status))
        {
            m_generationOverrideDialogInFlight = false;
            UpdateActionSummary(L"Select a validated model bundle before choosing generation settings.");
            co_return;
        }

        auto targetTrackIds = trackId.has_value()
                                  ? std::vector<int64_t>{*trackId}
                                  : m_catalogDomainState.selectedLibraryTrackIds;
        if (targetTrackIds.empty())
        {
            m_generationOverrideDialogInFlight = false;
            UpdateActionSummary(L"Select one or more library tracks before choosing generation settings.");
            co_return;
        }

        auto const projectionOptions = ResolveGenerationOverrideProjectionOptions(
            selectedModel,
            m_configurationDomainState.settingsCoordinator);
        auto const frozenTrackPolicies = CaptureGenerationOverrideTrackPolicies(
            targetTrackIds,
            m_catalogDomainState.snapshotState.LatestSnapshot().libraryTracks,
            projectionOptions);
        if (!frozenTrackPolicies.has_value())
        {
            m_generationOverrideDialogInFlight = false;
            UpdateActionSummary(L"Track state changed; review the library and try again.");
            co_return;
        }

        auto const primaryButtonText = trackId.has_value()
                                           ? hstring{frozenTrackPolicies->front().queueActionLabel}
                                           : hstring{L"Queue selected"};
        auto const profileState = ::Stereo2Spatial::LoadGenerationOverrideProfileState(
            m_configurationDomainState.settingsStore);
        auto const initialProfile = ::Stereo2Spatial::ResolveInitialGenerationOverrideProfile(
            profileState,
            m_configurationDomainState.settingsCoordinator);
        auto const result = std::make_shared<::Stereo2Spatial::GenerationOverrideDialogResult>();

        co_await ::Stereo2Spatial::ShowGenerationOverrideDialogAsync(
            XamlRoot(),
            m_configurationDomainState.settingsStore,
            initialProfile,
            profileState,
            ResolveSelectedModelMixStyleSchema(selectedModel),
            primaryButtonText,
            result);

        if (result->confirmed)
        {
            if (!GenerationOverrideTrackPoliciesMatch(
                    *frozenTrackPolicies,
                    m_catalogDomainState.snapshotState.LatestSnapshot().libraryTracks,
                    ResolveGenerationOverrideProjectionOptions(
                        selectedModel,
                        m_configurationDomainState.settingsCoordinator)))
            {
                m_generationOverrideDialogInFlight = false;
                UpdateActionSummary(L"Track state changed; review the library and try again.");
                co_return;
            }

            auto selectedTrackIdsSnapshot = trackId.has_value()
                                                ? std::optional<std::vector<int64_t>>{}
                                                : std::optional<std::vector<int64_t>>{targetTrackIds};
            auto queueContext = BuildLibraryQueueCommandContext(
                result->overrides,
                selectedModelDetails,
                std::move(selectedTrackIdsSnapshot));
            if (trackId.has_value())
            {
                co_await ::Stereo2Spatial::ExecuteQueueLibraryTrackGenerationCommandAsync(
                    std::move(queueContext),
                    *trackId);
            }
            else
            {
                co_await ::Stereo2Spatial::ExecuteQueueSelectedLibraryTrackGenerationCommandAsync(
                    std::move(queueContext),
                    false);
            }
        }
    }
    catch (...)
    {
        m_generationOverrideDialogInFlight = false;
        HandleUnexpectedAsyncFailure(
            std::current_exception(),
            L"generation_overrides.queue_with_settings",
            L"Opening generation settings or queueing their frozen request failed unexpectedly.",
            L"Couldn't use generation settings.");
        co_return;
    }
    m_generationOverrideDialogInFlight = false;
}
} // namespace winrt::Stereo2Spatial::implementation
