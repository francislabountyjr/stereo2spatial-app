#include "Shell/Catalog/CatalogLoader.h"

namespace Stereo2Spatial
{
ShellSnapshotRefreshResult ShellCatalogLoader::LoadSnapshot(
    ShellSnapshotRefreshRequest const& request)
{
    ShellSnapshotRefreshResult result;
    result.snapshot = LoadShellDataSnapshot(
        request.stateRootPath,
        request.selectedModelPathHint,
        request.loadOptions);
    result.projectedSnapshot = BuildShellViewProjection(
        result.snapshot,
        request.projectionOptions);
    return result;
}

ShellViewProjectedSnapshot ShellCatalogLoader::ReprojectSnapshot(
    ShellDataSnapshot const& snapshot,
    ShellViewProjectionOptions const& projectionOptions)
{
    return BuildShellViewProjection(snapshot, projectionOptions);
}
} // namespace Stereo2Spatial
