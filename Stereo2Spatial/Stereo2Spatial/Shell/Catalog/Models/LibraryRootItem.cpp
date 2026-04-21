#include "pch.h"

#include "Shell/Catalog/Models/LibraryRootItem.h"
#include "LibraryRootItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
LibraryRootItem::LibraryRootItem(
    hstring const& title,
    hstring const& summary,
    hstring const& pathText) : m_title(title),
                               m_summary(summary),
                               m_pathText(pathText)
{
}

hstring LibraryRootItem::Title() const noexcept
{
    return m_title;
}

hstring LibraryRootItem::Summary() const noexcept
{
    return m_summary;
}

hstring LibraryRootItem::PathText() const noexcept
{
    return m_pathText;
}
} // namespace winrt::Stereo2Spatial::implementation
