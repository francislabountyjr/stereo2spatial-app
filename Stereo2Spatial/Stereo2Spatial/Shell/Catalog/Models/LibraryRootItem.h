#pragma once

#include "LibraryRootItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct LibraryRootItem : LibraryRootItemT<LibraryRootItem>
{
    LibraryRootItem(
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& pathText);

    winrt::hstring Title() const noexcept;
    winrt::hstring Summary() const noexcept;
    winrt::hstring PathText() const noexcept;

  private:
    winrt::hstring m_title;
    winrt::hstring m_summary;
    winrt::hstring m_pathText;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct LibraryRootItem : LibraryRootItemT<LibraryRootItem, implementation::LibraryRootItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
