#pragma once

#include "LibraryQueueItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct LibraryQueueItem : LibraryQueueItemT<LibraryQueueItem>
{
    LibraryQueueItem(
        int64_t queueJobId,
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& pathText,
        bool canPrioritize,
        bool canCancel,
        bool canRetry,
        bool canRemove);

    int64_t QueueJobId() const noexcept;
    winrt::hstring Title() const noexcept;
    winrt::hstring Summary() const noexcept;
    void Summary(winrt::hstring const& value) noexcept;
    winrt::hstring Status() const noexcept;
    void Status(winrt::hstring const& value) noexcept;
    winrt::hstring PathText() const noexcept;
    bool CanPrioritize() const noexcept;
    void CanPrioritize(bool value) noexcept;
    bool CanCancel() const noexcept;
    void CanCancel(bool value) noexcept;
    bool CanRetry() const noexcept;
    void CanRetry(bool value) noexcept;
    bool CanRemove() const noexcept;
    void CanRemove(bool value) noexcept;
    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    int64_t m_queueJobId = 0;
    winrt::hstring m_title;
    winrt::hstring m_summary;
    winrt::hstring m_status;
    winrt::hstring m_pathText;
    bool m_canPrioritize = false;
    bool m_canCancel = false;
    bool m_canRetry = false;
    bool m_canRemove = false;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct LibraryQueueItem : LibraryQueueItemT<LibraryQueueItem, implementation::LibraryQueueItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
