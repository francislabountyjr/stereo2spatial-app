#pragma once

#include "ModelInventoryItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct ModelInventoryItem : ModelInventoryItemT<ModelInventoryItem>
{
    ModelInventoryItem(
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& pathText,
        winrt::hstring const& contractSummary);

    winrt::hstring Title() const noexcept;
    winrt::hstring Summary() const noexcept;
    winrt::hstring Status() const noexcept;
    winrt::hstring PathText() const noexcept;
    winrt::hstring ContractSummary() const noexcept;
    winrt::hstring ToString() const noexcept;

  private:
    winrt::hstring m_title;
    winrt::hstring m_summary;
    winrt::hstring m_status;
    winrt::hstring m_pathText;
    winrt::hstring m_contractSummary;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ModelInventoryItem : ModelInventoryItemT<ModelInventoryItem, implementation::ModelInventoryItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
