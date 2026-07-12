#pragma once

#include "LibraryTrackItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct LibraryTrackItem : LibraryTrackItemT<LibraryTrackItem>
{
    LibraryTrackItem(
        int64_t trackId,
        winrt::hstring const& title,
        winrt::hstring const& browseSummary,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& badgeText,
        winrt::hstring const& pathText,
        winrt::hstring const& spatialPath,
        winrt::hstring const& binauralPath,
        winrt::hstring const& queueActionLabel,
        winrt::hstring const& artist,
        winrt::hstring const& albumTitle,
        bool hasSpatial,
        bool hasBinaural,
        bool canQueueGeneration);

    int64_t TrackId() const noexcept;
    winrt::hstring TrackToken() const noexcept;
    winrt::hstring Title() const noexcept;
    winrt::hstring BrowseSummary() const noexcept;
    winrt::hstring Summary() const noexcept;
    void Summary(winrt::hstring const& value) noexcept;
    winrt::hstring Status() const noexcept;
    void Status(winrt::hstring const& value) noexcept;
    winrt::hstring BadgeText() const noexcept;
    void BadgeText(winrt::hstring const& value) noexcept;
    winrt::hstring PathText() const noexcept;
    winrt::hstring SpatialPath() const noexcept;
    void SpatialPath(winrt::hstring const& value) noexcept;
    winrt::hstring BinauralPath() const noexcept;
    void BinauralPath(winrt::hstring const& value) noexcept;
    winrt::hstring QueueActionLabel() const noexcept;
    void QueueActionLabel(winrt::hstring const& value) noexcept;
    winrt::hstring QueueSettingsAutomationId() const;
    winrt::hstring QueueSettingsAutomationName() const;
    winrt::hstring Artist() const noexcept;
    winrt::hstring AlbumTitle() const noexcept;
    bool CanPlaySource() const noexcept;
    bool CanPlaySpatial() const noexcept;
    bool CanPlayBinaural() const noexcept;
    bool CanPlayComparison() const noexcept;
    bool HasSpatial() const noexcept;
    void HasSpatial(bool value) noexcept;
    bool HasBinaural() const noexcept;
    void HasBinaural(bool value) noexcept;
    bool CanQueueGeneration() const noexcept;
    void CanQueueGeneration(bool value) noexcept;
    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    void RaisePropertyChanged(std::wstring_view propertyName);

    int64_t m_trackId = 0;
    winrt::hstring m_trackToken;
    winrt::hstring m_title;
    winrt::hstring m_browseSummary;
    winrt::hstring m_summary;
    winrt::hstring m_status;
    winrt::hstring m_badgeText;
    winrt::hstring m_pathText;
    winrt::hstring m_spatialPath;
    winrt::hstring m_binauralPath;
    winrt::hstring m_queueActionLabel;
    winrt::hstring m_artist;
    winrt::hstring m_albumTitle;
    bool m_hasSpatial = false;
    bool m_hasBinaural = false;
    bool m_canQueueGeneration = false;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct LibraryTrackItem : LibraryTrackItemT<LibraryTrackItem, implementation::LibraryTrackItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
