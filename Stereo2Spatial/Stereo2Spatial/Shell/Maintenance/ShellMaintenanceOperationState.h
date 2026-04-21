#pragma once

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellMaintenanceOperationState
{
    bool importLibraryRootInFlight = false;
    bool removeLibraryRootInFlight = false;
    bool rescanLibraryInFlight = false;
    bool historyMutationInFlight = false;
    bool exportDiagnosticsInFlight = false;
    winrt::Windows::Foundation::IAsyncAction importLibraryRootOperation{nullptr};
    winrt::Windows::Foundation::IAsyncAction rescanLibraryOperation{nullptr};
};
} // namespace Stereo2Spatial
