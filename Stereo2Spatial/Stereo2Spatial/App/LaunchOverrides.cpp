#include "pch.h"
#include "LaunchOverrides.h"

namespace
{
::Stereo2Spatial::LaunchOverrides g_launchOverrides;
}

namespace Stereo2Spatial
{
void SetLaunchOverrides(LaunchOverrides const& overrides)
{
    g_launchOverrides = overrides;
}

LaunchOverrides GetLaunchOverrides()
{
    return g_launchOverrides;
}
} // namespace Stereo2Spatial
