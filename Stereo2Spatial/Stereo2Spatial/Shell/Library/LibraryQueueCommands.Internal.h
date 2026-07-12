#pragma once

#include "Shell/Library/LibraryQueueCommands.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial::Detail::LibraryQueueCommands
{
namespace fs = std::filesystem;

inline winrt::hstring ToMessageHString(std::exception const& error)
{
    auto const* message = error.what();
    if (message == nullptr)
    {
        return {};
    }

    return winrt::to_hstring(std::string_view(message));
}

inline std::string GenerationDevicePreference(bool const preferGpu)
{
    return preferGpu ? std::string("auto") : std::string("cpu");
}

inline ::Stereo2Spatial::ShellLibraryGenerationQueueRequest BuildQueueRequest(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    ::Stereo2Spatial::ShellSelectedModelDetails const& selectedModel)
{
    auto const validation =
        ::Stereo2Spatial::ValidateModelBundle(fs::path(selectedModel.pathText));
    if (!validation.isValid || !validation.capabilities.has_value())
    {
        auto const summary = validation.summary.empty()
                                 ? std::wstring(L"Selected model bundle did not expose validated capabilities.")
                                 : validation.summary;
        throw std::runtime_error(winrt::to_string(winrt::hstring(summary)));
    }

    auto const identity =
        ::Stereo2Spatial::ResolveModelBundleIdentityForQueueing(fs::path(selectedModel.pathText));
    auto const outputMode = validation.capabilities->outputMode;
    auto const requiresHrtf =
        outputMode == s2s::model::SpatialOutputMode::SpeakerLayout;

    return ::Stereo2Spatial::ShellLibraryGenerationQueueRequest{
        .modelTitle = selectedModel.title,
        .modelPath = identity.canonicalBundlePath.empty()
                         ? selectedModel.pathText
                         : identity.canonicalBundlePath,
        .modelProvenanceKind = identity.provenanceKind,
        .modelProvenanceValue = identity.provenanceValue,
        .outputMode = outputMode,
        .hrtfTitle = !requiresHrtf || context.selectedHrtfPath.empty()
                         ? std::wstring{}
                         : fs::path(context.selectedHrtfPath).filename().native(),
        .hrtfPath = requiresHrtf ? context.selectedHrtfPath : std::wstring{},
        .generationSolverId = context.generationSolverId ? context.generationSolverId() : std::wstring{},
        .generationSolverSteps = context.generationSolverSteps ? context.generationSolverSteps() : 64,
        .generationSamplingOrderId = context.generationSamplingOrderId
                                         ? context.generationSamplingOrderId()
                                         : std::wstring{L"timestep_major"},
        .mixStyle = context.generationMixStyleValues
                        ? context.generationMixStyleValues()
                        : std::nullopt,
        .mixStyleLabel = context.generationMixStyleLabel
                             ? context.generationMixStyleLabel()
                             : std::wstring{},
        .generationSeed = context.generationSeed ? context.generationSeed() : s2s::model::kDefaultInferenceSeed,
    };
}

inline ::Stereo2Spatial::ShellLibraryGenerationQueueExecutionResult ExecuteEnqueueLibraryGenerationPlan(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    ::Stereo2Spatial::ShellLibraryGenerationQueueRequest const& request,
    ::Stereo2Spatial::ShellLibraryGenerationQueuePlan const& plan)
{
    if (context.enqueueLibraryGenerationPlan)
    {
        return context.enqueueLibraryGenerationPlan(
            context.stateRootPath,
            request,
            plan);
    }

    return ::Stereo2Spatial::EnqueueLibraryGenerationPlan(
        context.stateRootPath,
        request,
        plan);
}

inline ::Stereo2Spatial::ShellLibraryArtifactDeletionResult ExecuteDeleteLibraryArtifacts(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    ::Stereo2Spatial::ShellLibraryArtifactDeletionPlan const& plan,
    bool const deleteSpatialArtifacts,
    bool const deleteBinauralArtifacts)
{
    if (context.deleteLibraryArtifacts)
    {
        return context.deleteLibraryArtifacts(
            context.stateRootPath,
            plan,
            deleteSpatialArtifacts,
            deleteBinauralArtifacts);
    }

    return ::Stereo2Spatial::DeleteLibraryArtifacts(
        context.stateRootPath,
        plan,
        deleteSpatialArtifacts,
        deleteBinauralArtifacts);
}

inline ::Stereo2Spatial::ShellLibraryQueueMutationResult ExecuteModifyLibraryQueueJob(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    int64_t const queueJobId,
    ::Stereo2Spatial::ShellLibraryQueueMutationAction const action)
{
    if (context.modifyLibraryQueueJob)
    {
        return context.modifyLibraryQueueJob(
            context.stateRootPath,
            queueJobId,
            action);
    }

    return ::Stereo2Spatial::ModifyLibraryQueueJob(
        context.stateRootPath,
        queueJobId,
        action);
}

inline ::Stereo2Spatial::ShellLibraryQueueWorkerStepResult ExecuteLibraryQueueWorkerStep(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    ::Stereo2Spatial::ShellLibraryQueueWorkerStepContext const& stepContext)
{
    if (context.executeNextLibraryQueueWorkerStep)
    {
        return context.executeNextLibraryQueueWorkerStep(stepContext);
    }

    return ::Stereo2Spatial::ExecuteNextLibraryQueueWorkerStep(stepContext);
}

inline ::Stereo2Spatial::PreparedGenerationExecutor BuildPreparedGenerationExecutor(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context)
{
    if (context.makePreparedGenerationExecutor)
    {
        return context.makePreparedGenerationExecutor();
    }

    return {};
}

inline void ApplyRefreshedTracks(
    ::Stereo2Spatial::ShellLibraryQueueCommandContext const& context,
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const& refreshedTracks)
{
    if (!context.upsertLatestLibraryTrackSnapshot)
    {
        return;
    }

    for (auto const& trackSnapshot : refreshedTracks)
    {
        context.upsertLatestLibraryTrackSnapshot(trackSnapshot);
    }
}
} // namespace Stereo2Spatial::Detail::LibraryQueueCommands
