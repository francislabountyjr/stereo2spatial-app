#include "pch.h"

#include "Shell/Catalog/Models/HistoryJobItem.h"
#include "HistoryJobItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
HistoryJobItem::HistoryJobItem(
    int64_t const historyJobId,
    winrt::hstring const& title,
    winrt::hstring const& summary,
    winrt::hstring const& status,
    winrt::hstring const& pathText,
    winrt::hstring const& artifactSummary,
    winrt::hstring const& inferenceSummary)
    : m_historyJobId(historyJobId),
      m_title(title),
      m_summary(summary),
      m_status(status),
      m_pathText(pathText),
      m_artifactSummary(artifactSummary),
      m_inferenceSummary(inferenceSummary)
{
}

int64_t HistoryJobItem::HistoryJobId() const noexcept
{
    return m_historyJobId;
}

winrt::hstring HistoryJobItem::Title() const noexcept
{
    return m_title;
}

winrt::hstring HistoryJobItem::Summary() const noexcept
{
    return m_summary;
}

winrt::hstring HistoryJobItem::Status() const noexcept
{
    return m_status;
}

winrt::hstring HistoryJobItem::PathText() const noexcept
{
    return m_pathText;
}

winrt::hstring HistoryJobItem::ArtifactSummary() const noexcept
{
    return m_artifactSummary;
}

winrt::hstring HistoryJobItem::InferenceSummary() const noexcept
{
    return m_inferenceSummary;
}
} // namespace winrt::Stereo2Spatial::implementation
