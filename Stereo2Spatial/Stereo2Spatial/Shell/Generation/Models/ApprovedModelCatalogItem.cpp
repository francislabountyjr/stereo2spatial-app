#include "pch.h"

#include "Shell/Generation/Models/ApprovedModelCatalogItem.h"
#include "ApprovedModelCatalogItem.g.cpp"

#include "Shell/Catalog/Models/ModelInventoryItem.h"

namespace winrt::Stereo2Spatial::implementation
{
ApprovedModelCatalogItem::ApprovedModelCatalogItem(
    winrt::hstring const& modelId,
    winrt::hstring const& displayName,
    winrt::Stereo2Spatial::ModelArchitecture const architecture,
    winrt::Stereo2Spatial::ModelOutputMode const outputMode,
    bool const available)
    : m_modelId(modelId),
      m_displayName(displayName),
      m_architecture(architecture),
      m_outputMode(outputMode),
      m_available(available)
{
}

winrt::hstring ApprovedModelCatalogItem::ModelId() const noexcept
{
    return m_modelId;
}

winrt::hstring ApprovedModelCatalogItem::DisplayName() const noexcept
{
    return m_displayName;
}

winrt::Stereo2Spatial::ModelArchitecture ApprovedModelCatalogItem::Architecture() const noexcept
{
    return m_architecture;
}

winrt::Stereo2Spatial::ModelOutputMode ApprovedModelCatalogItem::OutputMode() const noexcept
{
    return m_outputMode;
}

bool ApprovedModelCatalogItem::IsAvailable() const noexcept
{
    return m_available;
}

winrt::hstring ApprovedModelCatalogItem::ArchitectureLabel() const
{
    return FormatModelArchitectureLabel(m_architecture);
}

winrt::hstring ApprovedModelCatalogItem::OutputLabel() const
{
    return FormatModelOutputLabel(m_outputMode);
}

winrt::hstring ApprovedModelCatalogItem::AvailabilityLabel() const
{
    return m_available ? L"Available" : L"Not available yet";
}

winrt::hstring ApprovedModelCatalogItem::CapabilitySummary() const
{
    return FormatModelCapabilitySummary(m_architecture, m_outputMode);
}

winrt::hstring ApprovedModelCatalogItem::CatalogSummary() const
{
    return CapabilitySummary() + L" \u00b7 " + AvailabilityLabel();
}

winrt::hstring ApprovedModelCatalogItem::ToString() const noexcept
{
    return m_displayName;
}
} // namespace winrt::Stereo2Spatial::implementation
