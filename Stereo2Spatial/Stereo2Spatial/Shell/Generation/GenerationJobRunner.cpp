#include "Shell/Generation/GenerationJobRunner.h"

#include "Workers/BrokeredGenerationRuntime.h"

#include <sstream>
#include <string>

#include <winrt/base.h>

namespace
{
std::wstring ToWide(std::string const& value)
{
    auto const hvalue = winrt::to_hstring(value);
    return std::wstring(hvalue.c_str(), hvalue.size());
}

std::wstring JoinWarnings(std::vector<std::string> const& warnings)
{
    if (warnings.empty())
    {
        return {};
    }

    std::wostringstream stream;
    for (std::size_t index = 0; index < warnings.size(); ++index)
    {
        if (index > 0)
        {
            stream << L" | ";
        }
        stream << ToWide(warnings[index]);
    }
    return stream.str();
}

std::wstring ProgressDetail(Stereo2Spatial::NativeGenerationProgress const& progress)
{
    if (!progress.detail.empty())
    {
        return ToWide(progress.detail);
    }

    return ToWide(progress.headline);
}
} // namespace

namespace Stereo2Spatial
{
GenerationJobExecutionUpdate ExecutePreparedGenerationJob(
    PreparedGenerationJob const& job,
    GenerationJobProgressCallback const& progressCallback,
    GenerationJobCancellationCallback const& cancellationCallback)
{
    auto const request = BuildNativeGenerationRequest(job);

    auto const result = RunBrokeredNativeGeneration(
        request,
        [&](NativeGenerationProgress const& progress)
        {
            if (progressCallback)
            {
                progressCallback(ProgressDetail(progress));
            }
        },
        cancellationCallback);

    GenerationJobExecutionUpdate update;
    if (result.noOp)
    {
        update.statusDetail = L"Skipped generation because the requested output files already existed.";
    }
    else if (result.spatialArtifactReused)
    {
        update.statusDetail =
            L"Reused the existing 7.1.4 file on " + ToWide(result.canonicalDevice) +
            L" and only ran the missing binaural step.";
    }
    else
    {
        update.statusDetail =
            L"Completed generation on " + ToWide(result.canonicalDevice) +
            L" and saved output files.";
    }
    update.spatialArtifactPath = result.spatialArtifactPath.native();
    update.binauralArtifactPath =
        result.binauralArtifactSkipped
            ? std::wstring{}
            : result.binauralArtifactPath.native();
    update.warningSummary = JoinWarnings(result.warnings);
    update.inputSampleRate = result.sampleRate;
    update.inputChannelCount = result.inputChannelCount;
    update.inputFrameCount = result.inputFrameCount;
    update.inputDurationSeconds = result.inputDurationSeconds;
    update.outputSampleRate = result.sampleRate;
    update.outputChannelCount = result.outputChannelCount;
    update.outputFrameCount = result.outputFrameCount;
    update.outputDurationSeconds = result.outputDurationSeconds;
    return update;
}
} // namespace Stereo2Spatial
