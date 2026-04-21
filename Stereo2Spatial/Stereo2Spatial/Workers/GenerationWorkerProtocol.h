#pragma once

#include "Runtime/NativeGenerationRuntime.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
inline constexpr uint32_t kGenerationWorkerProtocolVersion = 1;
inline constexpr std::size_t kDefaultGenerationWorkerMessageMaxPayloadBytes =
    8ull * 1024ull * 1024ull;

struct GenerationWorkerReadOptions
{
    std::chrono::milliseconds idleTimeout = std::chrono::milliseconds::max();
    void* processHandle = nullptr;
    std::size_t maxPayloadBytes = kDefaultGenerationWorkerMessageMaxPayloadBytes;
    std::string timeoutMessage;
};

std::string PathToUtf8(std::filesystem::path const& path);
std::filesystem::path PathFromUtf8(std::string_view path);

nlohmann::json SerializeGenerationWorkerHello();
nlohmann::json SerializeNativeGenerationRequestPayload(
    NativeGenerationRequest const& request);
NativeGenerationRequest DeserializeNativeGenerationRequestPayload(
    nlohmann::json const& payload);

nlohmann::json SerializeNativeGenerationProgressPayload(
    NativeGenerationProgress const& progress);
NativeGenerationProgress DeserializeNativeGenerationProgressPayload(
    nlohmann::json const& payload);

nlohmann::json SerializeNativeGenerationResultPayload(
    NativeGenerationResult const& result);
NativeGenerationResult DeserializeNativeGenerationResultPayload(
    nlohmann::json const& payload);

nlohmann::json SerializeNativeGenerationResidencyPayload(
    NativeGenerationModelResidency const& residency);
NativeGenerationModelResidency DeserializeNativeGenerationResidencyPayload(
    nlohmann::json const& payload);

bool TryWriteGenerationWorkerMessage(
    void* handle,
    nlohmann::json const& message);
std::optional<nlohmann::json> TryReadGenerationWorkerMessage(
    void* handle,
    GenerationWorkerReadOptions const& options = {});
} // namespace Stereo2Spatial
