#include "pch.h"

#include "Shell/Activity/ShellQueueSectionHost.h"

using namespace winrt;
using namespace Windows::Foundation::Collections;

namespace winrt::Stereo2Spatial::implementation
{
bool ShellQueueSectionHost::HasLibraryQueue() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->libraryQueue.Size() > 0;
        }
    }

    return false;
}

bool ShellQueueSectionHost::IsLibraryQueueEmpty() const
{
    return !HasLibraryQueue();
}

IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> ShellQueueSectionHost::LibraryQueue() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->libraryQueue;
        }
    }

    return nullptr;
}
} // namespace winrt::Stereo2Spatial::implementation
