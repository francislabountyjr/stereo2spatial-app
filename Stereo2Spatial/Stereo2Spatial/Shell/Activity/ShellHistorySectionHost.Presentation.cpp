#include "pch.h"

#include "Shell/Activity/ShellHistorySectionHost.h"

using namespace winrt;
using namespace Windows::Foundation::Collections;

namespace winrt::Stereo2Spatial::implementation
{
bool ShellHistorySectionHost::HasHistoryJobs() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogState = catalogReadAccess->CatalogDomainState())
        {
            return catalogState->snapshotState.TotalProjectedHistoryJobCount(
                       !catalogState->searchQuery.empty()) > 0;
        }
    }

    return false;
}

bool ShellHistorySectionHost::IsHistoryEmpty() const
{
    return !HasHistoryJobs();
}

IObservableVector<winrt::Stereo2Spatial::HistoryJobItem> ShellHistorySectionHost::HistoryJobs() const
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        if (auto const catalogDomainState = catalogReadAccess->CatalogDomainState())
        {
            return catalogDomainState->historyJobs;
        }
    }

    return nullptr;
}
} // namespace winrt::Stereo2Spatial::implementation
