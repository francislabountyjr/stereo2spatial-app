#include "Shell/Catalog/ShellViewProjection.h"

namespace Stereo2Spatial
{
LibraryQueuePolicyDecision EvaluateLibraryQueuePolicy(
    bool const hasSpatial,
    bool const hasBinaural,
    bool const canQueueGeneration,
    bool const autoDeleteSpatialArtifactEnabled,
    bool const autoSkipBinauralArtifactEnabled,
    bool const allowRegenerationWhenReady)
{
    LibraryQueuePolicyDecision decision;
    auto const wantsBinaural = !autoSkipBinauralArtifactEnabled;
    auto const wantsSpatialFinal = !autoDeleteSpatialArtifactEnabled;

    decision.readyForPolicy =
        (!wantsSpatialFinal || hasSpatial) &&
        (!wantsBinaural || hasBinaural);
    decision.deleteSpatialArtifactAfterBinaural = autoDeleteSpatialArtifactEnabled && wantsBinaural;

    auto const explicitRegeneration =
        allowRegenerationWhenReady &&
        canQueueGeneration &&
        decision.readyForPolicy &&
        (hasSpatial || hasBinaural);

    decision.regenerateSpatialArtifact = explicitRegeneration && hasSpatial;
    decision.writeBinauralArtifact =
        wantsBinaural &&
        (!hasBinaural || explicitRegeneration);
    decision.shouldQueue =
        canQueueGeneration &&
        (!decision.readyForPolicy || explicitRegeneration);

    if (decision.readyForPolicy)
    {
        decision.actionLabel = allowRegenerationWhenReady ? L"Regenerate" : L"Ready";
        return decision;
    }

    if (!wantsBinaural && !hasSpatial)
    {
        decision.actionLabel = L"Queue spatial";
        return decision;
    }

    if (wantsBinaural && hasSpatial && !hasBinaural)
    {
        decision.actionLabel = L"Queue binaural";
        return decision;
    }

    if (wantsBinaural && hasBinaural && !hasSpatial)
    {
        decision.actionLabel = L"Queue spatial";
        return decision;
    }

    decision.actionLabel = L"Queue generation";
    return decision;
}

LibraryTrackSnapshot ApplyLibraryTrackProjectionPolicy(
    LibraryTrackSnapshot snapshot,
    ShellViewProjectionOptions const& options)
{
    auto const queueDecision = EvaluateLibraryQueuePolicy(
        snapshot.hasSpatial,
        snapshot.hasBinaural,
        snapshot.canQueueGeneration,
        options.autoDeleteSpatialArtifactEnabled,
        options.autoSkipBinauralArtifactEnabled,
        true);
    if (!queueDecision.actionLabel.empty())
    {
        snapshot.queueActionLabel = queueDecision.actionLabel;
    }
    if (snapshot.canQueueGeneration && queueDecision.readyForPolicy)
    {
        if (options.autoDeleteSpatialArtifactEnabled && snapshot.hasBinaural && !snapshot.hasSpatial)
        {
            snapshot.status = L"Binaural Ready";
            snapshot.badgeText = L"Ready";
        }
        else if (options.autoSkipBinauralArtifactEnabled && snapshot.hasSpatial && !snapshot.hasBinaural)
        {
            snapshot.status = L"Spatial Ready";
            snapshot.badgeText = L"Ready";
        }
    }

    return snapshot;
}
} // namespace Stereo2Spatial
