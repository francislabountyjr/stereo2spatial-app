#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogLoader.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ConfigureCatalogProjectionLoaderContext(
    ::Stereo2Spatial::ShellCatalogProjectionCommandContext& context)
{
    context.loadLibraryTrackPage =
        [](
            std::wstring_view const stateRootPath,
            ::Stereo2Spatial::ShellViewProjectionOptions const& projectionOptions,
            uint32_t const offset,
            uint32_t const limit)
    {
        return ::Stereo2Spatial::ShellCatalogLoader::LoadLibraryTrackPage(
            stateRootPath,
            projectionOptions,
            offset,
            limit);
    };
    context.loadHistoryJobPage =
        [](
            std::wstring_view const stateRootPath,
            std::wstring_view const searchQuery,
            uint32_t const offset,
            uint32_t const limit)
    {
        return ::Stereo2Spatial::ShellCatalogLoader::LoadHistoryJobPage(
            stateRootPath,
            searchQuery,
            offset,
            limit);
    };
}
} // namespace winrt::Stereo2Spatial::implementation
