#include "pch.h"

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "ModelInventoryItem.g.cpp"

namespace winrt::Stereo2Spatial::implementation
{
winrt::hstring FormatModelArchitectureLabel(
    winrt::Stereo2Spatial::ModelArchitecture const architecture)
{
    if (architecture == winrt::Stereo2Spatial::ModelArchitecture::Waveform)
    {
        return L"V2 \u00b7 Waveform";
    }
    if (architecture == winrt::Stereo2Spatial::ModelArchitecture::LegacyVae)
    {
        return L"V1 \u00b7 EAR-VAE";
    }
    return L"Architecture unavailable";
}

winrt::hstring FormatModelOutputLabel(
    winrt::Stereo2Spatial::ModelOutputMode const outputMode,
    winrt::hstring const& channelLayout,
    int32_t const targetChannels)
{
    if (outputMode == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural)
    {
        return L"Direct binaural";
    }
    if (outputMode == winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout)
    {
        if (!channelLayout.empty())
        {
            return channelLayout + L" speaker layout";
        }
        if (targetChannels > 0)
        {
            return winrt::to_hstring(targetChannels) + L"-channel speaker layout";
        }
        return L"Speaker layout";
    }
    return L"Output unavailable";
}

winrt::hstring FormatModelCapabilitySummary(
    winrt::Stereo2Spatial::ModelArchitecture const architecture,
    winrt::Stereo2Spatial::ModelOutputMode const outputMode,
    winrt::hstring const& channelLayout,
    int32_t const targetChannels)
{
    return FormatModelArchitectureLabel(architecture) + L" \u00b7 " +
           FormatModelOutputLabel(outputMode, channelLayout, targetChannels);
}

ModelInventoryItem::ModelInventoryItem(
    winrt::hstring const& title,
    winrt::hstring const& summary,
    winrt::hstring const& status,
    winrt::hstring const& pathText,
    winrt::hstring const& contractSummary)
    : ModelInventoryItem(
          title,
          summary,
          status,
          pathText,
          contractSummary,
          false,
          winrt::Stereo2Spatial::ModelArchitecture::Unknown,
          winrt::Stereo2Spatial::ModelOutputMode::Unknown,
          false,
          0,
          0,
          {},
          0)
{
}

ModelInventoryItem::ModelInventoryItem(
    winrt::hstring const& title,
    winrt::hstring const& summary,
    winrt::hstring const& status,
    winrt::hstring const& pathText,
    winrt::hstring const& contractSummary,
    bool const hasCapabilities,
    winrt::Stereo2Spatial::ModelArchitecture const architecture,
    winrt::Stereo2Spatial::ModelOutputMode const outputMode,
    bool const requiresVae,
    int32_t const targetChannels,
    int32_t const sampleRate,
    winrt::hstring const& channelLayout,
    int32_t const mixStyleDim)
    : m_title(title),
      m_summary(summary),
      m_status(status),
      m_pathText(pathText),
      m_contractSummary(contractSummary),
      m_hasCapabilities(hasCapabilities),
      m_architecture(architecture),
      m_outputMode(outputMode),
      m_requiresVae(requiresVae),
      m_targetChannels(targetChannels),
      m_mixStyleDim(mixStyleDim),
      m_sampleRate(sampleRate),
      m_channelLayout(channelLayout)
{
}

winrt::hstring ModelInventoryItem::Title() const noexcept
{
    return m_title;
}

winrt::hstring ModelInventoryItem::Summary() const noexcept
{
    return m_summary;
}

winrt::hstring ModelInventoryItem::Status() const noexcept
{
    return m_status;
}

winrt::hstring ModelInventoryItem::PathText() const noexcept
{
    return m_pathText;
}

winrt::hstring ModelInventoryItem::ContractSummary() const noexcept
{
    return m_contractSummary;
}

bool ModelInventoryItem::HasCapabilities() const noexcept
{
    return m_hasCapabilities;
}

winrt::Stereo2Spatial::ModelArchitecture ModelInventoryItem::Architecture() const noexcept
{
    return m_architecture;
}

winrt::Stereo2Spatial::ModelOutputMode ModelInventoryItem::OutputMode() const noexcept
{
    return m_outputMode;
}

bool ModelInventoryItem::RequiresVae() const noexcept
{
    return m_requiresVae;
}

int32_t ModelInventoryItem::TargetChannels() const noexcept
{
    return m_targetChannels;
}

int32_t ModelInventoryItem::MixStyleDim() const noexcept
{
    return m_mixStyleDim;
}

int32_t ModelInventoryItem::SampleRate() const noexcept
{
    return m_sampleRate;
}

winrt::hstring ModelInventoryItem::ChannelLayout() const noexcept
{
    return m_channelLayout;
}

winrt::hstring ModelInventoryItem::ArchitectureLabel() const
{
    if (!m_hasCapabilities)
    {
        return {};
    }
    return FormatModelArchitectureLabel(m_architecture);
}

winrt::hstring ModelInventoryItem::OutputLabel() const
{
    if (!m_hasCapabilities)
    {
        return {};
    }
    return FormatModelOutputLabel(m_outputMode, m_channelLayout, m_targetChannels);
}

winrt::hstring ModelInventoryItem::CapabilitySummary() const
{
    if (!m_hasCapabilities)
    {
        return {};
    }
    return FormatModelCapabilitySummary(
               m_architecture,
               m_outputMode,
               m_channelLayout,
               m_targetChannels) +
           L" \u00b7 " + MixStyleCapabilityLabel();
}

winrt::hstring ModelInventoryItem::MixStyleCapabilityLabel() const
{
    if (!m_hasCapabilities)
    {
        return {};
    }
    if (SupportsMixStyleConditioning())
    {
        return L"Mix-style controls available";
    }
    if (m_mixStyleDim > 0)
    {
        return L"Mix-style schema unsupported";
    }
    return L"Unconditioned only";
}

bool ModelInventoryItem::SupportsMixStyleConditioning() const noexcept
{
    if (!m_hasCapabilities ||
        m_architecture != winrt::Stereo2Spatial::ModelArchitecture::Waveform)
    {
        return false;
    }

    return (m_outputMode == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural &&
            m_targetChannels == 2 &&
            m_mixStyleDim == 10) ||
           (m_outputMode == winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout &&
            m_targetChannels == 12 &&
            m_mixStyleDim == 13);
}

bool ModelInventoryItem::UsesHrtf() const noexcept
{
    return m_hasCapabilities &&
           m_outputMode == winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout;
}

winrt::hstring ModelInventoryItem::ToString() const noexcept
{
    return m_title;
}
} // namespace winrt::Stereo2Spatial::implementation
