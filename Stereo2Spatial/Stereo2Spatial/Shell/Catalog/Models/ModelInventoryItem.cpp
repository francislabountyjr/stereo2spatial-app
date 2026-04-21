#include "pch.h"

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "ModelInventoryItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
ModelInventoryItem::ModelInventoryItem(
    winrt::hstring const& title,
    winrt::hstring const& summary,
    winrt::hstring const& status,
    winrt::hstring const& pathText,
    winrt::hstring const& contractSummary)
    : m_title(title),
      m_summary(summary),
      m_status(status),
      m_pathText(pathText),
      m_contractSummary(contractSummary)
{
}

winrt::hstring ModelInventoryItem::Title() const noexcept
{
    return m_title;
}

winrt::hstring ModelInventoryItem::Summary() const noexcept
{
    return m_summary;
}

winrt::hstring ModelInventoryItem::Status() const noexcept
{
    return m_status;
}

winrt::hstring ModelInventoryItem::PathText() const noexcept
{
    return m_pathText;
}

winrt::hstring ModelInventoryItem::ContractSummary() const noexcept
{
    return m_contractSummary;
}

winrt::hstring ModelInventoryItem::ToString() const noexcept
{
    return m_title;
}
} // namespace winrt::Stereo2Spatial::implementation
