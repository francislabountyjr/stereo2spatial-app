#include "pch.h"

#include "GenerationWorkerHost.h"

#include "Diagnostics/DiagnosticsService.h"
#include "GenerationWorkerProtocol.h"
#include "Runtime/NativeGenerationRuntime.h"

#include <nlohmann/json.hpp>

#include <memory>
#include <stdexcept>
#include <string>

namespace
{
constexpr char const* kMessageType = "message_type";

struct HandleCloser
{
    void operator()(void* handle) const noexcept
    {
        if (handle != nullptr && handle != INVALID_HANDLE_VALUE)
        {
            ::CloseHandle(static_cast<HANDLE>(handle));
        }
    }
};

using UniqueHandle = std::unique_ptr<void, HandleCloser>;

bool IsCancellationRequested(HANDLE const cancelEvent) noexcept
{
    return cancelEvent != nullptr &&
           cancelEvent != INVALID_HANDLE_VALUE &&
           ::WaitForSingleObject(cancelEvent, 0) == WAIT_OBJECT_0;
}

std::optional<std::string> JsonStringValue(
    nlohmann::json const& message,
    char const* key)
{
    auto const entry = message.find(key);
    if (entry == message.end() || !entry->is_string())
    {
        return std::nullopt;
    }

    return entry->get<std::string>();
}

bool TryWriteErrorMessage(
    HANDLE const outputHandle,
    std::string_view const category,
    std::string_view const errorMessage)
{
    return Stereo2Spatial::TryWriteGenerationWorkerMessage(
        outputHandle,
        {
            {kMessageType, "error"},
            {"category", std::string(category)},
            {"message", std::string(errorMessage)},
        });
}

bool HandleGenerationWorkerMessage(
    HANDLE const outputHandle,
    HANDLE const cancelEvent,
    nlohmann::json const& message)
{
    auto const messageType = JsonStringValue(message, kMessageType);
    if (!messageType.has_value())
    {
        return TryWriteErrorMessage(
            outputHandle,
            "protocol",
            "The generation worker received a malformed message.");
    }

    if (*messageType == "get_residency")
    {
        auto const residency = Stereo2Spatial::GetNativeGenerationModelResidency();
        return Stereo2Spatial::TryWriteGenerationWorkerMessage(
            outputHandle,
            {
                {kMessageType, "residency"},
                {"residency", Stereo2Spatial::SerializeNativeGenerationResidencyPayload(residency)},
            });
    }

    if (*messageType == "load_model")
    {
        auto const bundlePath = Stereo2Spatial::PathFromUtf8(
            JsonStringValue(message, "bundle_path").value_or(std::string{}));
        auto const devicePreference =
            JsonStringValue(message, "device_preference").value_or("auto");
        auto const residency =
            Stereo2Spatial::LoadNativeGenerationModel(bundlePath, devicePreference);
        return Stereo2Spatial::TryWriteGenerationWorkerMessage(
            outputHandle,
            {
                {kMessageType, "residency"},
                {"residency", Stereo2Spatial::SerializeNativeGenerationResidencyPayload(residency)},
            });
    }

    if (*messageType == "unload_model")
    {
        Stereo2Spatial::UnloadNativeGenerationModel();
        return Stereo2Spatial::TryWriteGenerationWorkerMessage(
            outputHandle,
            {
                {kMessageType, "ack"},
                {"operation", "unload_model"},
            });
    }

    if (*messageType == "shutdown")
    {
        if (!Stereo2Spatial::TryWriteGenerationWorkerMessage(
                outputHandle,
                {
                    {kMessageType, "ack"},
                    {"operation", "shutdown"},
                }))
        {
            return false;
        }

        return false;
    }

    if (*messageType == "run_generation")
    {
        auto const requestEntry = message.find("request");
        if (requestEntry == message.end() || !requestEntry->is_object())
        {
            return TryWriteErrorMessage(
                outputHandle,
                "protocol",
                "The generation worker run request was missing its payload.");
        }

        auto const request =
            Stereo2Spatial::DeserializeNativeGenerationRequestPayload(*requestEntry);
        auto const result = Stereo2Spatial::RunNativeGeneration(
            request,
            [outputHandle](Stereo2Spatial::NativeGenerationProgress const& progress)
            {
                if (!Stereo2Spatial::TryWriteGenerationWorkerMessage(
                        outputHandle,
                        {
                            {kMessageType, "progress"},
                            {"progress", Stereo2Spatial::SerializeNativeGenerationProgressPayload(progress)},
                        }))
                {
                    throw std::runtime_error(
                        "Reporting generation worker progress to the shell failed.");
                }
            },
            [cancelEvent]() noexcept
            {
                return IsCancellationRequested(cancelEvent);
            });

        return Stereo2Spatial::TryWriteGenerationWorkerMessage(
            outputHandle,
            {
                {kMessageType, "result"},
                {"result", Stereo2Spatial::SerializeNativeGenerationResultPayload(result)},
            });
    }

    return TryWriteErrorMessage(
        outputHandle,
        "protocol",
        "The generation worker received an unsupported message type.");
}
} // namespace

namespace Stereo2Spatial
{
int RunGenerationWorkerProcess(AppProcessLaunchOptions const& options) noexcept
{
    try
    {
        if (!options.runGenerationWorker ||
            options.generationWorkerCancelEventName.empty())
        {
            return 1;
        }

        auto const inputHandle = ::GetStdHandle(STD_INPUT_HANDLE);
        auto const outputHandle = ::GetStdHandle(STD_OUTPUT_HANDLE);
        if (inputHandle == nullptr ||
            inputHandle == INVALID_HANDLE_VALUE ||
            outputHandle == nullptr ||
            outputHandle == INVALID_HANDLE_VALUE)
        {
            throw std::runtime_error(
                "The generation worker started without valid stdio handles.");
        }

        auto const cancelEvent = ::OpenEventW(
            SYNCHRONIZE,
            FALSE,
            options.generationWorkerCancelEventName.c_str());
        if (cancelEvent == nullptr)
        {
            throw std::runtime_error(
                "The generation worker could not open its cancellation event.");
        }

        UniqueHandle closeCancelEvent(cancelEvent);

        if (!TryWriteGenerationWorkerMessage(
                outputHandle,
                SerializeGenerationWorkerHello()))
        {
            throw std::runtime_error(
                "The generation worker could not send its startup handshake.");
        }

        while (true)
        {
            auto const message = TryReadGenerationWorkerMessage(inputHandle);
            if (!message.has_value())
            {
                return 0;
            }

            try
            {
                if (!HandleGenerationWorkerMessage(
                        outputHandle,
                        cancelEvent,
                        *message))
                {
                    return 0;
                }
            }
            catch (GenerationCancelledException const& error)
            {
                if (!TryWriteErrorMessage(outputHandle, "cancelled", error.what()))
                {
                    return 0;
                }
            }
            catch (std::exception const& error)
            {
                LogDiagnosticsException(
                    L"generation_worker.command_failed",
                    L"Generation worker command failed.",
                    error);
                if (!TryWriteErrorMessage(outputHandle, "runtime", error.what()))
                {
                    return 0;
                }
            }
            catch (...)
            {
                LogDiagnosticsUnknownException(
                    L"generation_worker.command_failed",
                    L"Generation worker command failed.");
                if (!TryWriteErrorMessage(
                        outputHandle,
                        "runtime",
                        "The generation worker command failed unexpectedly."))
                {
                    return 0;
                }
            }
        }
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"generation_worker.startup_failed",
            L"Generation worker startup failed.",
            error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"generation_worker.startup_failed",
            L"Generation worker startup failed.");
    }

    return 1;
}
} // namespace Stereo2Spatial
