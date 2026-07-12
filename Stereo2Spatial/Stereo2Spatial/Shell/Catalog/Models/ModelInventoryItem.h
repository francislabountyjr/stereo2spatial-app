#pragma once

#include "ModelInventoryItem.g.h"

namespace winrt::Stereo2Spatial::implementation
{
winrt::hstring FormatModelArchitectureLabel(
    winrt::Stereo2Spatial::ModelArchitecture architecture);
winrt::hstring FormatModelOutputLabel(
    winrt::Stereo2Spatial::ModelOutputMode outputMode,
    winrt::hstring const& channelLayout = {},
    int32_t targetChannels = 0);
winrt::hstring FormatModelCapabilitySummary(
    winrt::Stereo2Spatial::ModelArchitecture architecture,
    winrt::Stereo2Spatial::ModelOutputMode outputMode,
    winrt::hstring const& channelLayout = {},
    int32_t targetChannels = 0);

struct ModelInventoryItem : ModelInventoryItemT<ModelInventoryItem>
{
    ModelInventoryItem(
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& pathText,
        winrt::hstring const& contractSummary);
    ModelInventoryItem(
        winrt::hstring const& title,
        winrt::hstring const& summary,
        winrt::hstring const& status,
        winrt::hstring const& pathText,
        winrt::hstring const& contractSummary,
        bool hasCapabilities,
        winrt::Stereo2Spatial::ModelArchitecture architecture,
        winrt::Stereo2Spatial::ModelOutputMode outputMode,
        bool requiresVae,
        int32_t targetChannels,
        int32_t sampleRate,
        winrt::hstring const& channelLayout,
        int32_t mixStyleDim = 0);

    winrt::hstring Title() const noexcept;
    winrt::hstring Summary() const noexcept;
    winrt::hstring Status() const noexcept;
    winrt::hstring PathText() const noexcept;
    winrt::hstring ContractSummary() const noexcept;
    bool HasCapabilities() const noexcept;
    winrt::Stereo2Spatial::ModelArchitecture Architecture() const noexcept;
    winrt::Stereo2Spatial::ModelOutputMode OutputMode() const noexcept;
    bool RequiresVae() const noexcept;
    int32_t TargetChannels() const noexcept;
    int32_t MixStyleDim() const noexcept;
    int32_t SampleRate() const noexcept;
    winrt::hstring ChannelLayout() const noexcept;
    winrt::hstring ArchitectureLabel() const;
    winrt::hstring OutputLabel() const;
    winrt::hstring CapabilitySummary() const;
    winrt::hstring MixStyleCapabilityLabel() const;
    bool SupportsMixStyleConditioning() const noexcept;
    bool UsesHrtf() const noexcept;
    winrt::hstring ToString() const noexcept;

  private:
    winrt::hstring m_title;
    winrt::hstring m_summary;
    winrt::hstring m_status;
    winrt::hstring m_pathText;
    winrt::hstring m_contractSummary;
    bool m_hasCapabilities = false;
    winrt::Stereo2Spatial::ModelArchitecture m_architecture =
        winrt::Stereo2Spatial::ModelArchitecture::Unknown;
    winrt::Stereo2Spatial::ModelOutputMode m_outputMode =
        winrt::Stereo2Spatial::ModelOutputMode::Unknown;
    bool m_requiresVae = false;
    int32_t m_targetChannels = 0;
    int32_t m_mixStyleDim = 0;
    int32_t m_sampleRate = 0;
    winrt::hstring m_channelLayout;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ModelInventoryItem : ModelInventoryItemT<ModelInventoryItem, implementation::ModelInventoryItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
