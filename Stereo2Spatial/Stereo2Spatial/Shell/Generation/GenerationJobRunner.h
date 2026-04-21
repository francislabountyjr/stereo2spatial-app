#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "Data/GenerationHistoryDatabase.h"
#include "Runtime/NativeGenerationRuntime.h"

namespace Stereo2Spatial
{
using GenerationJobProgressCallback = std::function<void(std::wstring_view)>;
using GenerationJobCancellationCallback = std::function<bool()>;

NativeGenerationRequest BuildNativeGenerationRequest(GenerationHistoryDatabase::PreparedJob const& job);

GenerationHistoryDatabase::ExecutionUpdate ExecutePreparedGenerationJob(
    GenerationHistoryDatabase::PreparedJob const& job,
    GenerationJobProgressCallback const& progressCallback = {},
    GenerationJobCancellationCallback const& cancellationCallback = {});
} // namespace Stereo2Spatial
