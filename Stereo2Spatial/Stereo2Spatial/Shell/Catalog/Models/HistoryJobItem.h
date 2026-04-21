#pragma once

#include <cstdint>

#include "HistoryJobItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct HistoryJobItem : HistoryJobItemT<HistoryJobItem>
{
    HistoryJobItem(
        int64_t historyJobId,
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& pathText,
        winrt::hstring const& artifactSummary,
        winrt::hstring const& inferenceSummary);

    int64_t HistoryJobId() const noexcept;
    winrt::hstring Title() const noexcept;
    winrt::hstring Summary() const noexcept;
    winrt::hstring Status() const noexcept;
    winrt::hstring PathText() const noexcept;
    winrt::hstring ArtifactSummary() const noexcept;
    winrt::hstring InferenceSummary() const noexcept;

  private:
    int64_t m_historyJobId = 0;
    winrt::hstring m_title;
    winrt::hstring m_summary;
    winrt::hstring m_status;
    winrt::hstring m_pathText;
    winrt::hstring m_artifactSummary;
    winrt::hstring m_inferenceSummary;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct HistoryJobItem : HistoryJobItemT<HistoryJobItem, implementation::HistoryJobItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
