#pragma once

#include <string>

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Generation/GenerationAssetCommands.h"

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellGenerationAssetsDomainState
{
    winrt::Stereo2Spatial::ModelInventoryItem selectedModel{nullptr};
    std::wstring selectedModelPath;
    std::wstring selectedHrtfPath;
    std::wstring loadedRuntimeModelPath;
    ShellGenerationAssetOperationState operationState;
    winrt::Windows::Foundation::IAsyncAction recommendedModelDownloadOperation{nullptr};
};
} // namespace Stereo2Spatial
