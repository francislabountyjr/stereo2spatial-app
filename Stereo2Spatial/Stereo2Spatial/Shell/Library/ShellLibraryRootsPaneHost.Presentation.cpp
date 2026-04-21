#include "pch.h"

#include "Shell/Library/ShellLibraryRootsPaneHost.h"

using namespace winrt;
using namespace Windows::Foundation::Collections;

namespace winrt::Stereo2Spatial::implementation
{
IObservableVector<winrt::Stereo2Spatial::LibraryRootItem> ShellLibraryRootsPaneHost::LibraryRoots() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->libraryRoots;
        }
    }

    return nullptr;
}

bool ShellLibraryRootsPaneHost::HasLibraryRoots() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->libraryRoots.Size() > 0;
        }
    }

    return false;
}

bool ShellLibraryRootsPaneHost::IsLibraryRootsEmpty() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->libraryRoots.Size() == 0;
        }
    }

    return true;
}

bool ShellLibraryRootsPaneHost::CanCancelLibraryImport() const
{
    if (auto const maintenanceReadAccess = m_maintenanceReadAccess.lock())
    {
        if (auto const maintenanceOperationState = maintenanceReadAccess->MaintenanceOperationState())
        {
            return maintenanceOperationState->importLibraryRootInFlight;
        }
    }

    return false;
}

bool ShellLibraryRootsPaneHost::CanCancelLibraryRescan() const
{
    if (auto const maintenanceReadAccess = m_maintenanceReadAccess.lock())
    {
        if (auto const maintenanceOperationState = maintenanceReadAccess->MaintenanceOperationState())
        {
            return maintenanceOperationState->rescanLibraryInFlight;
        }
    }

    return false;
}
} // namespace winrt::Stereo2Spatial::implementation
