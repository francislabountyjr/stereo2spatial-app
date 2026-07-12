#include "Shell/Catalog/ShellViewProjection.Internal.h"

#include <initializer_list>
#include <utility>

namespace
{
bool MatchesSearch(
    std::wstring_view const searchQuery,
    std::initializer_list<std::wstring_view> const fields)
{
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(fields),
        searchQuery);
}

bool MatchesTrackSearch(
    std::wstring_view const searchQuery,
    Stereo2Spatial::LibraryTrackSnapshot const& track)
{
    return MatchesSearch(
        searchQuery,
        {
            track.title,
            track.browseSummary,
            track.summary,
            track.artist,
            track.albumTitle,
            track.status,
            track.badgeText,
            track.pathText,
            track.queueActionLabel,
        });
}
} // namespace

namespace Stereo2Spatial::Detail::ShellViewProjection
{
std::vector<LibraryTrackSnapshot> BuildProjectedLibraryTracksCore(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    ShellViewProjectionOptions const& options,
    std::wstring_view const searchQuery)
{
    auto const hasSearch = !searchQuery.empty();
    auto const requiresTrackProjection =
        options.autoDeleteSpatialArtifactEnabled ||
        options.autoSkipBinauralArtifactEnabled ||
        options.outputMode == s2s::model::SpatialOutputMode::DirectBinaural;

    if (!hasSearch && !requiresTrackProjection)
    {
        return libraryTracks;
    }

    std::vector<LibraryTrackSnapshot> projectedTracks;
    projectedTracks.reserve(libraryTracks.size());
    for (auto const& track : libraryTracks)
    {
        if (!requiresTrackProjection)
        {
            if (hasSearch && !MatchesTrackSearch(searchQuery, track))
            {
                continue;
            }

            projectedTracks.push_back(track);
            continue;
        }

        auto projectedTrack = Stereo2Spatial::ApplyLibraryTrackProjectionPolicy(track, options);
        if (hasSearch && !MatchesTrackSearch(searchQuery, projectedTrack))
        {
            continue;
        }

        projectedTracks.push_back(std::move(projectedTrack));
    }

    return projectedTracks;
}
} // namespace Stereo2Spatial::Detail::ShellViewProjection

namespace Stereo2Spatial
{
std::vector<LibraryTrackSnapshot> BuildProjectedLibraryTracks(
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    ShellViewProjectionOptions const& options)
{
    return Detail::ShellViewProjection::BuildProjectedLibraryTracksCore(
        libraryTracks,
        options,
        NormalizeShellSearchText(options.searchQuery));
}
} // namespace Stereo2Spatial
