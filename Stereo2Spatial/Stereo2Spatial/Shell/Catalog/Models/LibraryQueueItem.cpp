#include "pch.h"

#include "Shell/Catalog/Models/LibraryQueueItem.h"
#include "LibraryQueueItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
LibraryQueueItem::LibraryQueueItem(
    int64_t queueJobId,
    hstring const& title,
    hstring const& summary,
    hstring const& status,
    hstring const& pathText,
    bool const canPrioritize,
    bool const canCancel,
    bool const canRetry,
    bool const canRemove) : m_queueJobId(queueJobId),
                            m_title(title),
                            m_summary(summary),
                            m_status(status),
                            m_pathText(pathText),
                            m_canPrioritize(canPrioritize),
                            m_canCancel(canCancel),
                            m_canRetry(canRetry),
                            m_canRemove(canRemove)
{
}

int64_t LibraryQueueItem::QueueJobId() const noexcept
{
    return m_queueJobId;
}

hstring LibraryQueueItem::Title() const noexcept
{
    return m_title;
}

hstring LibraryQueueItem::Summary() const noexcept
{
    return m_summary;
}

void LibraryQueueItem::Summary(hstring const& value) noexcept
{
    if (m_summary == value)
    {
        return;
    }

    m_summary = value;
    RaisePropertyChanged(L"Summary");
}

hstring LibraryQueueItem::Status() const noexcept
{
    return m_status;
}

void LibraryQueueItem::Status(hstring const& value) noexcept
{
    if (m_status == value)
    {
        return;
    }

    m_status = value;
    RaisePropertyChanged(L"Status");
}

hstring LibraryQueueItem::PathText() const noexcept
{
    return m_pathText;
}

bool LibraryQueueItem::CanPrioritize() const noexcept
{
    return m_canPrioritize;
}

void LibraryQueueItem::CanPrioritize(bool const value) noexcept
{
    if (m_canPrioritize == value)
    {
        return;
    }

    m_canPrioritize = value;
    RaisePropertyChanged(L"CanPrioritize");
}

bool LibraryQueueItem::CanCancel() const noexcept
{
    return m_canCancel;
}

void LibraryQueueItem::CanCancel(bool const value) noexcept
{
    if (m_canCancel == value)
    {
        return;
    }

    m_canCancel = value;
    RaisePropertyChanged(L"CanCancel");
}

bool LibraryQueueItem::CanRetry() const noexcept
{
    return m_canRetry;
}

void LibraryQueueItem::CanRetry(bool const value) noexcept
{
    if (m_canRetry == value)
    {
        return;
    }

    m_canRetry = value;
    RaisePropertyChanged(L"CanRetry");
}

bool LibraryQueueItem::CanRemove() const noexcept
{
    return m_canRemove;
}

void LibraryQueueItem::CanRemove(bool const value) noexcept
{
    if (m_canRemove == value)
    {
        return;
    }

    m_canRemove = value;
    RaisePropertyChanged(L"CanRemove");
}

winrt::event_token LibraryQueueItem::PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void LibraryQueueItem::PropertyChanged(winrt::event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void LibraryQueueItem::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(*this, Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{winrt::hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
