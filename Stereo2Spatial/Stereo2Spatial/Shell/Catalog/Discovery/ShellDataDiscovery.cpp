#include "Diagnostics/DiagnosticsService.h"
#include "Data/GenerationHistoryDatabase.h"
#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Data/LibraryStateDatabase.h"
#include "Infrastructure/PathSecurity.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <sstream>
#include <system_error>

namespace
{
namespace fs = std::filesystem;
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;

std::wstring ToWString(fs::path const& path)
{
    return path.lexically_normal().native();
}

std::wstring ToWString(std::string const& value)
{
    return std::wstring(value.begin(), value.end());
}

constexpr std::wstring_view kInterruptedGenerationRecoveryError =
    L"Generation stopped because the app closed before it finished.";
constexpr std::wstring_view kRecoveredShellHistoryCompletionDetail =
    L"Recovered completed generation after the app closed before history finished syncing.";

bool PathTokensEqual(std::wstring_view left, std::wstring_view right)
{
    return ::Stereo2Spatial::PathTokensEqual(left, right);
}

size_t CountManagedModelRoots(fs::path const& modelsRoot)
{
    std::error_code error;
    size_t count = 0;
    for (auto const& entry : fs::directory_iterator(modelsRoot, fs::directory_options::skip_permission_denied, error))
    {
        if (entry.is_directory())
        {
            ++count;
        }
    }

    return count;
}

void AppendDetailToken(
    std::wstring& details,
    std::wstring_view const key,
    std::wstring_view const value)
{
    if (value.empty())
    {
        return;
    }

    if (!details.empty())
    {
        details += L"; ";
    }

    details += key;
    details += L"=";
    details += value;
}

void LogStateDirectoryWarning(
    fs::path const& directoryPath,
    std::wstring_view const category,
    std::error_code const& error)
{
    std::wstring details;
    AppendDetailToken(details, L"category", category);
    AppendDetailToken(details, L"path", ToWString(directoryPath));
    AppendDetailToken(details, L"error_code", std::to_wstring(error.value()));
    AppendDetailToken(details, L"error_message", ToWString(error.message()));
    Stereo2Spatial::LogDiagnosticsWarning(
        L"shell.state_root_directory_unavailable",
        L"Startup could not ensure a required state directory.",
        details);
}

void EnsureShellStateDirectory(
    fs::path const& directoryPath,
    std::wstring_view const category,
    size_t& failureCount)
{
    std::error_code error;
    fs::create_directories(directoryPath, error);
    if (!error)
    {
        return;
    }

    ++failureCount;
    LogStateDirectoryWarning(directoryPath, category, error);
}

void AppendModelInventorySnapshot(
    std::vector<Stereo2Spatial::ModelInventorySnapshot>& items,
    fs::path const& modelRoot,
    std::wstring_view contractSummary)
{
    Stereo2Spatial::ModelInventorySnapshot item;
    item.title = modelRoot.filename().native();
    try
    {
        auto const manifest =
            Stereo2Spatial::TryLoadHuggingFaceBundleInstallManifestMetadata(modelRoot);
        if (manifest && PathTokensEqual(manifest->provider, L"huggingface"))
        {
            auto const displayName =
                manifest->displayName.empty()
                    ? Stereo2Spatial::HuggingFaceRepositoryDisplayName(manifest->repoId)
                    : manifest->displayName;
            if (!displayName.empty())
            {
                item.title = displayName;
            }
        }
    }
    catch (std::exception const& error)
    {
        Stereo2Spatial::LogDiagnosticsException(
            L"model.inventory_manifest_invalid",
            L"Falling back to the managed model folder name because the install manifest could not be parsed.",
            error);
    }
    item.contractSummary = std::wstring(contractSummary);
    auto const validation = Stereo2Spatial::ValidateModelBundle(modelRoot);
    item.pathText = validation.canonicalBundlePath.empty()
                        ? ToWString(modelRoot)
                        : validation.canonicalBundlePath;
    item.status = validation.status;
    item.summary = validation.summary;
    if (validation.capabilities.has_value())
    {
        item.hasCapabilities = true;
        item.architecture = validation.capabilities->architecture;
        item.outputMode = validation.capabilities->outputMode;
        item.requiresVae = validation.capabilities->requiresVae;
        item.targetChannels = validation.capabilities->targetChannels;
        item.mixStyleDim = validation.capabilities->mixStyleDim;
        item.sampleRate = validation.capabilities->sampleRate;
        item.channelLayout = validation.capabilities->channelLayout;
    }

    items.push_back(std::move(item));
}

} // namespace

namespace Stereo2Spatial
{
InterruptedGenerationRecoverySummary RecoverInterruptedGenerationState(std::wstring_view stateRootPath)
{
    HistoryDb::EnsureDatabase(stateRootPath);
    EnsureLibraryStateDatabase(stateRootPath);

    InterruptedGenerationRecoverySummary summary;
    auto const activeShellJobs = HistoryDb::LoadActiveJobs(stateRootPath);
    auto const findActiveShellJobForQueueAttempt =
        [&](int64_t queueJobId, int64_t queueAttempt) -> HistoryDb::ActiveJobSnapshot const*
    {
        if (queueJobId == 0 || queueAttempt <= 0)
        {
            return nullptr;
        }

        auto const match = std::find_if(
            activeShellJobs.begin(),
            activeShellJobs.end(),
            [queueJobId, queueAttempt](HistoryDb::ActiveJobSnapshot const& job)
            {
                return job.queueJobId == queueJobId && job.queueAttempt == queueAttempt;
            });
        return match == activeShellJobs.end() ? nullptr : &(*match);
    };
    for (auto const& shellJob : activeShellJobs)
    {
        if (shellJob.queueJobId != 0)
        {
            auto const queueJob = LoadLibraryGenerationJob(stateRootPath, shellJob.queueJobId);
            if (queueJob.has_value())
            {
                if (queueJob->historyJobId != 0)
                {
                    if (queueJob->historyJobId != shellJob.jobId)
                    {
                        HistoryDb::FailJob(stateRootPath, shellJob.jobId, kInterruptedGenerationRecoveryError);
                        ++summary.failedShellJobs;
                        continue;
                    }
                }
                else if (queueJob->queueAttempt != shellJob.queueAttempt)
                {
                    HistoryDb::FailJob(stateRootPath, shellJob.jobId, kInterruptedGenerationRecoveryError);
                    ++summary.failedShellJobs;
                    continue;
                }

                if (queueJob->status == L"completed")
                {
                    HistoryDb::ExecutionUpdate update;
                    update.statusDetail =
                        queueJob->statusDetail.empty()
                            ? std::wstring(kRecoveredShellHistoryCompletionDetail)
                            : queueJob->statusDetail;
                    update.spatialArtifactPath = queueJob->spatialArtifactPath;
                    update.binauralArtifactPath = queueJob->binauralArtifactPath;
                    HistoryDb::CompleteJob(stateRootPath, shellJob.jobId, update);
                    ++summary.completedShellJobs;
                    continue;
                }

                if (queueJob->status == L"failed")
                {
                    auto const errorText =
                        queueJob->errorText.empty()
                            ? std::wstring(kInterruptedGenerationRecoveryError)
                            : queueJob->errorText;
                    HistoryDb::FailJob(stateRootPath, shellJob.jobId, errorText);
                    ++summary.failedShellJobs;
                    continue;
                }

                if (queueJob->status == L"cancelled")
                {
                    HistoryDb::FailJob(
                        stateRootPath,
                        shellJob.jobId,
                        L"Generation was cancelled before it finished.");
                    ++summary.failedShellJobs;
                    continue;
                }

                if (queueJob->status == L"running")
                {
                    continue;
                }
            }
        }

        HistoryDb::FailJob(stateRootPath, shellJob.jobId, kInterruptedGenerationRecoveryError);
        ++summary.failedShellJobs;
    }

    auto const runningLibraryJobs = LoadRunningLibraryGenerationJobs(stateRootPath);
    for (auto const& libraryJob : runningLibraryJobs)
    {
        auto const activeShellJob =
            findActiveShellJobForQueueAttempt(libraryJob.queueJobId, libraryJob.queueAttempt);
        auto historyJobId =
            libraryJob.historyJobId != 0
                ? libraryJob.historyJobId
                : (activeShellJob != nullptr ? activeShellJob->jobId : 0);
        if (historyJobId == 0)
        {
            HistoryDb::PreparedJob shellJob;
            shellJob.sessionName = libraryJob.title;
            shellJob.inputTitle = libraryJob.title;
            shellJob.inputPath = libraryJob.sourcePath;
            shellJob.modelTitle = libraryJob.modelTitle;
            shellJob.modelPath = libraryJob.modelPath;
            shellJob.hrtfTitle = libraryJob.hrtfTitle;
            shellJob.hrtfPath = libraryJob.hrtfPath;
            shellJob.outputRoot = libraryJob.outputRoot;
            shellJob.queueJobId = libraryJob.queueJobId;
            shellJob.queueAttempt = libraryJob.queueAttempt;
            historyJobId = HistoryDb::StartQueuedJobExecution(
                stateRootPath,
                shellJob,
                kInterruptedGenerationRecoveryError);
        }
        else if (libraryJob.historyJobId == 0)
        {
            BindLibraryGenerationJobHistory(
                stateRootPath,
                libraryJob.queueJobId,
                libraryJob.queueAttempt,
                historyJobId);
        }

        if (libraryJob.cancelRequested)
        {
            HistoryDb::CancelQueuedJobExecution(
                stateRootPath,
                libraryJob.queueJobId,
                libraryJob.trackId,
                historyJobId,
                L"Generation was cancelled before the app finished stopping the running job.");
        }
        else
        {
            HistoryDb::FailQueuedJobExecution(
                stateRootPath,
                libraryJob.queueJobId,
                libraryJob.trackId,
                historyJobId,
                kInterruptedGenerationRecoveryError);
            if (historyJobId != 0)
            {
                ++summary.failedShellJobs;
            }
            ++summary.failedLibraryJobs;
        }
    }

    if (summary.completedShellJobs > 0 ||
        summary.failedShellJobs > 0 ||
        summary.failedLibraryJobs > 0)
    {
        LogDiagnosticsInfo(
            L"generation.recovery",
            L"Recovered interrupted generation state during startup.",
            L"completed_shell_jobs=" + std::to_wstring(summary.completedShellJobs) +
                L"; failed_shell_jobs=" + std::to_wstring(summary.failedShellJobs) +
                L"; failed_library_jobs=" + std::to_wstring(summary.failedLibraryJobs));
    }

    return summary;
}

ShellDataSnapshot LoadShellDataSnapshot(
    std::wstring_view stateRootPath,
    std::wstring_view selectedModelPathHint,
    ShellDataLoadOptions const& loadOptions)
{
    namespace fs = std::filesystem;

    ShellDataSnapshot snapshot;
    snapshot.stateRootPath = std::wstring(stateRootPath);

    fs::path const stateRoot(snapshot.stateRootPath);
    fs::path const modelsRoot = stateRoot / L"models";
    fs::path const outputsRoot = stateRoot / L"outputs";
    fs::path const logsRoot = stateRoot / L"logs";

    size_t stateDirectoryFailureCount = 0;
    EnsureShellStateDirectory(modelsRoot, L"models", stateDirectoryFailureCount);
    EnsureShellStateDirectory(outputsRoot, L"outputs", stateDirectoryFailureCount);
    EnsureShellStateDirectory(logsRoot, L"logs", stateDirectoryFailureCount);
    if (stateDirectoryFailureCount > 0)
    {
        snapshot.healthWarningSummary =
            L"Startup is degraded: Stereo2Spatial couldn't prepare " +
            std::to_wstring(stateDirectoryFailureCount) +
            L" required state folder(s). Some library, output, or diagnostics features may fail until the state root is writable.";
    }

    HistoryDb::EnsureDatabase(snapshot.stateRootPath);
    EnsureLibraryStateDatabase(snapshot.stateRootPath);

    std::error_code error;
    auto const loadFullModelInventory = loadOptions.loadModelInventory;
    auto const searchActive = !loadOptions.searchQuery.empty();
    auto const overallLibraryTrackTotalCount = CountLibraryTracks(snapshot.stateRootPath);
    auto const overallHistoryJobTotalCount = HistoryDb::CountHistory(snapshot.stateRootPath);

    snapshot.managedModelsPath = ToWString(modelsRoot);
    snapshot.outputsPath = ToWString(outputsRoot);
    snapshot.logsPath = ToWString(logsRoot);

    for (auto const& root : LoadLibraryRoots(snapshot.stateRootPath))
    {
        LibraryRootSnapshot item;
        item.title = root.title;
        item.summary = root.summary;
        item.pathText = root.pathText;
        snapshot.libraryRoots.push_back(std::move(item));
    }

    snapshot.libraryTrackTotalCount = searchActive
                                          ? CountLibraryTracksMatching(
                                                snapshot.stateRootPath,
                                                loadOptions.searchQuery,
                                                loadOptions.autoDeleteSpatialArtifactEnabled,
                                                loadOptions.autoSkipBinauralArtifactEnabled)
                                          : overallLibraryTrackTotalCount;
    auto const loadFullLibraryTracks =
        loadOptions.initialLibraryTrackCount == 0;
    auto loadedLibraryTracks =
        searchActive
            ? (loadFullLibraryTracks
                   ? LoadLibraryTracksMatching(
                         snapshot.stateRootPath,
                         loadOptions.searchQuery,
                         loadOptions.autoDeleteSpatialArtifactEnabled,
                         loadOptions.autoSkipBinauralArtifactEnabled)
                   : LoadLibraryTracksMatchingPage(
                         snapshot.stateRootPath,
                         loadOptions.searchQuery,
                         loadOptions.autoDeleteSpatialArtifactEnabled,
                         loadOptions.autoSkipBinauralArtifactEnabled,
                         0,
                         loadOptions.initialLibraryTrackCount))
            : (loadFullLibraryTracks
                   ? LoadLibraryTracks(snapshot.stateRootPath)
                   : LoadLibraryTracksPage(
                         snapshot.stateRootPath,
                         0,
                         loadOptions.initialLibraryTrackCount));
    snapshot.libraryTracksFullyLoaded =
        loadFullLibraryTracks ||
        loadedLibraryTracks.size() >= snapshot.libraryTrackTotalCount;

    for (auto const& track : loadedLibraryTracks)
    {
        LibraryTrackSnapshot item;
        item.trackId = track.trackId;
        item.title = track.title;
        item.browseSummary = track.browseSummary;
        item.summary = track.summary;
        item.status = track.status;
        item.badgeText = track.badgeText;
        item.pathText = track.pathText;
        item.spatialPath = track.spatialPath;
        item.binauralPath = track.binauralPath;
        item.artist = track.artist;
        item.albumTitle = track.albumTitle;
        item.queueActionLabel = track.queueActionLabel;
        item.hasSpatial = track.hasSpatial;
        item.hasBinaural = track.hasBinaural;
        item.canQueueGeneration = track.canQueueGeneration;
        snapshot.libraryTracks.push_back(std::move(item));
    }

    for (auto const& queueItem : LoadLibraryGenerationQueue(snapshot.stateRootPath))
    {
        LibraryQueueSnapshot item;
        item.queueJobId = queueItem.queueJobId;
        item.title = queueItem.title;
        item.summary = queueItem.summary;
        item.status = queueItem.status;
        item.pathText = queueItem.pathText;
        item.canPrioritize = queueItem.canPrioritize;
        item.canCancel = queueItem.canCancel;
        item.canRetry = queueItem.canRetry;
        item.canRemove = queueItem.canRemove;
        snapshot.libraryQueue.push_back(std::move(item));
    }

    if (loadFullModelInventory)
    {
        for (auto const& entry : fs::directory_iterator(modelsRoot, fs::directory_options::skip_permission_denied, error))
        {
            if (!entry.is_directory())
            {
                continue;
            }

            AppendModelInventorySnapshot(
                snapshot.modelInventory,
                entry.path(),
                L"Stereo2Spatial model");
        }
        snapshot.modelInventoryTotalCount = snapshot.modelInventory.size();
        snapshot.modelInventoryFullyLoaded = true;
    }
    else
    {
        snapshot.modelInventoryTotalCount = CountManagedModelRoots(modelsRoot);
        snapshot.modelInventoryFullyLoaded = snapshot.modelInventoryTotalCount == 0;
    }
    error.clear();

    auto const selectedModelPath = std::wstring(selectedModelPathHint);
    if (!selectedModelPath.empty())
    {
        auto const selectedModelRoot = fs::path(selectedModelPath).lexically_normal();
        auto const alreadyPresent = std::any_of(
            snapshot.modelInventory.begin(),
            snapshot.modelInventory.end(),
            [&](ModelInventorySnapshot const& item)
            {
                return PathTokensEqual(item.pathText, selectedModelRoot.native());
            });

        if (!alreadyPresent)
        {
            std::error_code selectedError;
            if (fs::exists(selectedModelRoot, selectedError) &&
                !selectedError &&
                fs::is_directory(selectedModelRoot, selectedError))
            {
                AppendModelInventorySnapshot(
                    snapshot.modelInventory,
                    selectedModelRoot,
                    L"Local model");
                if (!PathTokensEqual(selectedModelRoot.parent_path().native(), modelsRoot.native()))
                {
                    ++snapshot.modelInventoryTotalCount;
                }
            }
        }
    }

    snapshot.modelInventoryFullyLoaded =
        snapshot.modelInventory.size() >= snapshot.modelInventoryTotalCount;

    std::sort(
        snapshot.modelInventory.begin(),
        snapshot.modelInventory.end(),
        [](ModelInventorySnapshot const& left, ModelInventorySnapshot const& right)
        {
            return left.title < right.title;
        });

    snapshot.historyJobTotalCount = searchActive
                                        ? HistoryDb::CountHistoryMatching(
                                              snapshot.stateRootPath,
                                              loadOptions.searchQuery)
                                        : overallHistoryJobTotalCount;
    auto const loadFullHistoryJobs =
        loadOptions.initialHistoryJobCount == 0;
    auto loadedHistoryJobs =
        searchActive
            ? (loadFullHistoryJobs
                   ? HistoryDb::LoadHistoryMatching(
                         snapshot.stateRootPath,
                         loadOptions.searchQuery)
                   : HistoryDb::LoadHistoryMatchingPage(
                         snapshot.stateRootPath,
                         loadOptions.searchQuery,
                         0,
                         loadOptions.initialHistoryJobCount))
            : (loadFullHistoryJobs
                   ? HistoryDb::LoadHistory(snapshot.stateRootPath)
                   : HistoryDb::LoadHistoryPage(
                         snapshot.stateRootPath,
                         0,
                         loadOptions.initialHistoryJobCount));
    snapshot.historyJobsFullyLoaded =
        loadFullHistoryJobs ||
        loadedHistoryJobs.size() >= snapshot.historyJobTotalCount;

    for (auto const& job : loadedHistoryJobs)
    {
        HistoryJobSnapshot item;
        item.jobId = job.jobId;
        item.title = job.title;
        item.summary = job.summary;
        item.status = job.status;
        item.pathText = job.pathText;
        item.artifactSummary = job.artifactSummary;
        item.inferenceSummary = job.inferenceSummary;
        snapshot.historyJobs.push_back(std::move(item));
    }

    if (snapshot.libraryTrackTotalCount == 0 &&
        snapshot.libraryQueue.empty() &&
        snapshot.modelInventoryTotalCount == 0 &&
        snapshot.historyJobTotalCount == 0)
    {
        snapshot.refreshSummary =
            L"Stereo2Spatial is ready. Add a music folder or a model to get started.";
    }
    else
    {
        snapshot.refreshSummary = L"Detected " +
                                  std::to_wstring(snapshot.libraryRoots.size()) + L" library root(s), " +
                                  std::to_wstring(overallLibraryTrackTotalCount) + L" tracked source file(s), " +
                                  std::to_wstring(snapshot.libraryQueue.size()) + L" queue item(s), " +
                                  std::to_wstring(snapshot.modelInventoryTotalCount) + L" model(s), and " +
                                  std::to_wstring(overallHistoryJobTotalCount) + L" activity item(s).";
    }

    return snapshot;
}
} // namespace Stereo2Spatial
