#pragma once

#include <string>

namespace Stereo2Spatial
{
enum class ShellViewSection
{
    Library,
    Queue,
    History,
    About,
    Settings,
};

struct ShellSectionPresentation
{
    std::wstring subtitle;
    std::wstring heading;
    std::wstring description;
    bool libraryVisible = false;
    bool queueVisible = false;
    bool historyVisible = false;
    bool aboutVisible = false;
    bool settingsVisible = false;
};

struct ShellSectionActivationPlan
{
    bool clearSettingsInventoryExpansion = false;
    bool queueThemeVisualProbe = false;
};

[[nodiscard]] ShellSectionPresentation BuildShellSectionPresentation(
    ShellViewSection section);
[[nodiscard]] ShellSectionActivationPlan BuildShellSectionActivationPlan(
    ShellViewSection section,
    bool hasSettingsNamespacePrefix);
} // namespace Stereo2Spatial
