#include "pch.h"

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "LibraryTrackItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
LibraryTrackItem::LibraryTrackItem(
    int64_t trackId,
    hstring const& title,
    hstring const& browseSummary,
    hstring const& summary,
    hstring const& status,
    hstring const& badgeText,
    hstring const& pathText,
    hstring const& spatialPath,
    hstring const& binauralPath,
    hstring const& queueActionLabel,
    hstring const& artist,
    hstring const& albumTitle,
    bool const hasSpatial,
    bool const hasBinaural,
    bool const canQueueGeneration) : m_trackId(trackId),
                                     m_trackToken(to_hstring(trackId)),
                                     m_title(title),
                                     m_browseSummary(browseSummary),
                                     m_summary(summary),
                                     m_status(status),
                                     m_badgeText(badgeText),
                                     m_pathText(pathText),
                                     m_spatialPath(spatialPath),
                                     m_binauralPath(binauralPath),
                                     m_queueActionLabel(queueActionLabel),
                                     m_artist(artist),
                                     m_albumTitle(albumTitle),
                                     m_hasSpatial(hasSpatial),
                                     m_hasBinaural(hasBinaural),
                                     m_canQueueGeneration(canQueueGeneration)
{
}

int64_t LibraryTrackItem::TrackId() const noexcept
{
    return m_trackId;
}

hstring LibraryTrackItem::TrackToken() const noexcept
{
    return m_trackToken;
}

hstring LibraryTrackItem::Title() const noexcept
{
    return m_title;
}

hstring LibraryTrackItem::BrowseSummary() const noexcept
{
    return m_browseSummary;
}

hstring LibraryTrackItem::Summary() const noexcept
{
    return m_summary;
}

void LibraryTrackItem::Summary(hstring const& value) noexcept
{
    if (m_summary == value)
    {
        return;
    }

    m_summary = value;
    RaisePropertyChanged(L"Summary");
}

hstring LibraryTrackItem::Status() const noexcept
{
    return m_status;
}

void LibraryTrackItem::Status(hstring const& value) noexcept
{
    if (m_status == value)
    {
        return;
    }

    m_status = value;
    RaisePropertyChanged(L"Status");
}

hstring LibraryTrackItem::BadgeText() const noexcept
{
    return m_badgeText;
}

void LibraryTrackItem::BadgeText(hstring const& value) noexcept
{
    if (m_badgeText == value)
    {
        return;
    }

    m_badgeText = value;
    RaisePropertyChanged(L"BadgeText");
}

hstring LibraryTrackItem::PathText() const noexcept
{
    return m_pathText;
}

hstring LibraryTrackItem::SpatialPath() const noexcept
{
    return m_spatialPath;
}

void LibraryTrackItem::SpatialPath(hstring const& value) noexcept
{
    if (m_spatialPath == value)
    {
        return;
    }

    m_spatialPath = value;
    RaisePropertyChanged(L"SpatialPath");
    RaisePropertyChanged(L"CanPlaySpatial");
}

hstring LibraryTrackItem::BinauralPath() const noexcept
{
    return m_binauralPath;
}

void LibraryTrackItem::BinauralPath(hstring const& value) noexcept
{
    if (m_binauralPath == value)
    {
        return;
    }

    m_binauralPath = value;
    RaisePropertyChanged(L"BinauralPath");
    RaisePropertyChanged(L"CanPlayBinaural");
    RaisePropertyChanged(L"CanPlayComparison");
}

hstring LibraryTrackItem::QueueActionLabel() const noexcept
{
    return m_queueActionLabel;
}

void LibraryTrackItem::QueueActionLabel(hstring const& value) noexcept
{
    if (m_queueActionLabel == value)
    {
        return;
    }

    m_queueActionLabel = value;
    RaisePropertyChanged(L"QueueActionLabel");
}

hstring LibraryTrackItem::QueueSettingsAutomationId() const
{
    return hstring{L"QueueLibraryTrackSettingsButton_"} + m_trackToken;
}

hstring LibraryTrackItem::QueueSettingsAutomationName() const
{
    return hstring{L"Generation settings for "} + m_title;
}

hstring LibraryTrackItem::Artist() const noexcept
{
    return m_artist;
}

hstring LibraryTrackItem::AlbumTitle() const noexcept
{
    return m_albumTitle;
}

bool LibraryTrackItem::CanPlaySource() const noexcept
{
    return !m_pathText.empty();
}

bool LibraryTrackItem::CanPlaySpatial() const noexcept
{
    return m_hasSpatial && !m_spatialPath.empty();
}

bool LibraryTrackItem::CanPlayBinaural() const noexcept
{
    return m_hasBinaural && !m_binauralPath.empty();
}

bool LibraryTrackItem::CanPlayComparison() const noexcept
{
    return CanPlayBinaural();
}

bool LibraryTrackItem::HasSpatial() const noexcept
{
    return m_hasSpatial;
}

void LibraryTrackItem::HasSpatial(bool const value) noexcept
{
    if (m_hasSpatial == value)
    {
        return;
    }

    m_hasSpatial = value;
    RaisePropertyChanged(L"HasSpatial");
    RaisePropertyChanged(L"CanPlaySpatial");
}

bool LibraryTrackItem::HasBinaural() const noexcept
{
    return m_hasBinaural;
}

void LibraryTrackItem::HasBinaural(bool const value) noexcept
{
    if (m_hasBinaural == value)
    {
        return;
    }

    m_hasBinaural = value;
    RaisePropertyChanged(L"HasBinaural");
    RaisePropertyChanged(L"CanPlayBinaural");
    RaisePropertyChanged(L"CanPlayComparison");
}

bool LibraryTrackItem::CanQueueGeneration() const noexcept
{
    return m_canQueueGeneration;
}

void LibraryTrackItem::CanQueueGeneration(bool const value) noexcept
{
    if (m_canQueueGeneration == value)
    {
        return;
    }

    m_canQueueGeneration = value;
    RaisePropertyChanged(L"CanQueueGeneration");
}

winrt::event_token LibraryTrackItem::PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void LibraryTrackItem::PropertyChanged(winrt::event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void LibraryTrackItem::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(*this, Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{winrt::hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
