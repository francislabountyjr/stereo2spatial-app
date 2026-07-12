#pragma once

#include "ApprovedModelCatalogItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct ApprovedModelCatalogItem : ApprovedModelCatalogItemT<ApprovedModelCatalogItem>
{
    ApprovedModelCatalogItem(
        winrt::hstring const& modelId,
        winrt::hstring const& displayName,
        winrt::Stereo2Spatial::ModelArchitecture architecture,
        winrt::Stereo2Spatial::ModelOutputMode outputMode,
        bool available);

    winrt::hstring ModelId() const noexcept;
    winrt::hstring DisplayName() const noexcept;
    winrt::Stereo2Spatial::ModelArchitecture Architecture() const noexcept;
    winrt::Stereo2Spatial::ModelOutputMode OutputMode() const noexcept;
    bool IsAvailable() const noexcept;
    winrt::hstring ArchitectureLabel() const;
    winrt::hstring OutputLabel() const;
    winrt::hstring AvailabilityLabel() const;
    winrt::hstring CapabilitySummary() const;
    winrt::hstring CatalogSummary() const;
    winrt::hstring ToString() const noexcept;

  private:
    winrt::hstring m_modelId;
    winrt::hstring m_displayName;
    winrt::Stereo2Spatial::ModelArchitecture m_architecture =
        winrt::Stereo2Spatial::ModelArchitecture::Unknown;
    winrt::Stereo2Spatial::ModelOutputMode m_outputMode =
        winrt::Stereo2Spatial::ModelOutputMode::Unknown;
    bool m_available = false;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ApprovedModelCatalogItem : ApprovedModelCatalogItemT<ApprovedModelCatalogItem, implementation::ApprovedModelCatalogItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
