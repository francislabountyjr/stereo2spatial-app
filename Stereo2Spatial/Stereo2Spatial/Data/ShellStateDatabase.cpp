#include "ShellStateDatabase.h"
#include "ShellStateDatabase.Internal.h"
#include "MixStyleValueSerialization.h"
#include "Shell/Catalog/ShellViewProjection.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma comment(lib, "winsqlite3.lib")

namespace
{
namespace fs = std::filesystem;
namespace ShellDb = Stereo2Spatial::Detail::ShellStateDatabase;

using ShellDb::BindText;
using ShellDb::CurrentTimeMs;
using ShellDb::GenerationJobStatus;
using ShellDb::GenerationJobStatusToken;
using ShellDb::NormalizeGenerationJobStatus;
using ShellDb::OpenDatabase;
using ShellDb::Prepare;
using ShellDb::StepDone;
using ShellDb::TryParseGenerationJobStatus;
using ShellDb::Utf8ToWide;

std::wstring AbsoluteOutputPath(std::wstring_view outputRoot)
{
    if (outputRoot.empty())
    {
        return {};
    }

    std::error_code error;
    auto const absolute = fs::absolute(fs::path(outputRoot), error);
    if (error)
    {
        return std::wstring(outputRoot);
    }

    return absolute.native();
}

std::wstring FormatDurationSeconds(double value)
{
    std::wostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

std::wstring InferenceSolverDisplayName(std::wstring_view value)
{
    if (value == L"res6s")
    {
        return L"RES6S";
    }

    if (value == L"midpoint_rk2")
    {
        return L"Midpoint RK2";
    }

    if (value == L"unipc")
    {
        return L"UniPC";
    }

    if (value == L"euler")
    {
        return L"Euler";
    }

    if (value == L"auto")
    {
        return L"Model default";
    }

    return L"Heun";
}

std::wstring FormatInferenceSummary(
    std::wstring_view solver,
    int64_t solverSteps,
    std::wstring_view samplingOrder,
    int64_t generationSeed,
    bool const hasMixStyle,
    std::wstring_view mixStyleLabel)
{
    auto summary = L"Sampler: " + InferenceSolverDisplayName(solver);
    if (solver != L"auto")
    {
        summary += L" | Steps: " + std::to_wstring(std::max<int64_t>(1, solverSteps));
    }
    summary += samplingOrder == L"window_major"
                   ? L" | Section by section"
                   : L" | Whole song";
    summary += L" | Variation seed: " + std::to_wstring(generationSeed);
    summary += hasMixStyle
                   ? L" | Sound style: " +
                         (mixStyleLabel.empty()
                              ? std::wstring(L"Custom")
                              : std::wstring(mixStyleLabel))
                   : L" | Sound style: No style";
    return summary;
}

std::wstring SummaryForStatus(
    std::wstring_view status,
    std::wstring_view statusDetail,
    std::wstring_view errorText,
    std::wstring_view inputTitle,
    std::wstring_view modelTitle)
{
    auto const parsedStatus = TryParseGenerationJobStatus(status);
    if (!errorText.empty())
    {
        return std::wstring(errorText);
    }

    if (!statusDetail.empty())
    {
        return std::wstring(statusDetail);
    }

    if (parsedStatus.has_value() &&
        *parsedStatus == GenerationJobStatus::Prepared)
    {
        return L"Prepared generation using " + std::wstring(inputTitle) +
               L" and " + std::wstring(modelTitle) + L".";
    }

    if (parsedStatus.has_value() &&
        *parsedStatus == GenerationJobStatus::Running)
    {
        return L"Running generation.";
    }

    if (parsedStatus.has_value() &&
        *parsedStatus == GenerationJobStatus::Completed)
    {
        return L"Completed generation and saved output files.";
    }

    if (parsedStatus.has_value() &&
        *parsedStatus == GenerationJobStatus::Failed)
    {
        return L"Generation setup failed.";
    }

    if (parsedStatus.has_value() &&
        *parsedStatus == GenerationJobStatus::Cancelled)
    {
        return L"Generation was cancelled before completion.";
    }

    return std::wstring(status);
}

Stereo2Spatial::GenerationJobHistoryEntry ReadGenerationJobHistoryEntry(sqlite3_stmt* statement)
{
    auto const jobId = sqlite3_column_int64(statement, 0);
    auto const sessionName = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 1)));
    auto const inputTitle = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 2)));
    auto const modelTitle = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 3)));
    auto const outputRoot = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 4)));
    auto const hrtfTitle = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 5)));
    auto const status = NormalizeGenerationJobStatus(
        Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 6))));
    auto const statusDetail = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 7)));
    auto const errorText = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 8)));
    auto const spatialArtifactPath = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 9)));
    auto const binauralArtifactPath = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 10)));
    auto const warningSummary = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 11)));
    auto const outputSampleRate = sqlite3_column_int64(statement, 12);
    auto const outputChannelCount = sqlite3_column_int64(statement, 13);
    auto const outputDurationSeconds = sqlite3_column_double(statement, 14);
    auto const inferenceSolver = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 15)));
    auto const inferenceSolverSteps = sqlite3_column_int64(statement, 16);
    auto const samplingOrder = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 17)));
    auto const generationSeed = sqlite3_column_int64(statement, 18);
    auto const mixStyle = Stereo2Spatial::MixStyleValueSerialization::Deserialize(
        Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 19))));
    auto const mixStyleLabel =
        Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, 20)));

    Stereo2Spatial::GenerationJobHistoryEntry entry;
    entry.jobId = jobId;
    entry.title = sessionName;
    entry.status = status;
    entry.summary = SummaryForStatus(status, statusDetail, errorText, inputTitle, modelTitle);
    entry.pathText = AbsoluteOutputPath(outputRoot);

    entry.artifactSummary =
        L"Source: " + inputTitle +
        L" | Model: " + modelTitle;

    if (!hrtfTitle.empty())
    {
        entry.artifactSummary += L" | HRTF: " + hrtfTitle;
    }

    if (!spatialArtifactPath.empty())
    {
        entry.artifactSummary +=
            L" | 7.1.4 file ready" +
            (outputSampleRate > 0
                 ? L" at " + std::to_wstring(outputSampleRate) + L" Hz"
                 : L"");
        if (outputChannelCount > 0)
        {
            entry.artifactSummary += L" | " + std::to_wstring(outputChannelCount) + L" ch";
        }
        if (outputDurationSeconds > 0.0)
        {
            entry.artifactSummary += L" | " + FormatDurationSeconds(outputDurationSeconds) + L" s";
        }
        if (!binauralArtifactPath.empty())
        {
            entry.artifactSummary += L" | Binaural file ready";
        }
    }
    else if (!binauralArtifactPath.empty())
    {
        entry.artifactSummary +=
            L" | Binaural file ready" +
            (outputSampleRate > 0
                 ? L" at " + std::to_wstring(outputSampleRate) + L" Hz"
                 : L"");
        if (outputChannelCount > 0)
        {
            entry.artifactSummary += L" | " + std::to_wstring(outputChannelCount) + L" ch";
        }
        if (outputDurationSeconds > 0.0)
        {
            entry.artifactSummary += L" | " + FormatDurationSeconds(outputDurationSeconds) + L" s";
        }
    }

    if (!warningSummary.empty())
    {
        entry.artifactSummary += L" | Warning: " + warningSummary;
    }

    entry.inferenceSummary = FormatInferenceSummary(
        inferenceSolver,
        inferenceSolverSteps,
        samplingOrder,
        generationSeed,
        mixStyle.has_value(),
        mixStyleLabel);
    entry.mixStyle = mixStyle;
    entry.mixStyleLabel = mixStyleLabel;

    return entry;
}

std::vector<Stereo2Spatial::GenerationJobHistoryEntry> LoadGenerationJobHistoryRange(
    std::wstring_view stateRootPath,
    std::optional<uint32_t> offset = std::nullopt,
    std::optional<uint32_t> limit = std::nullopt)
{
    auto db = OpenDatabase(stateRootPath);
    std::string sql =
        "SELECT id, session_name, input_title, model_title, output_root, "
        "hrtf_title, status, status_detail, error_text, "
        "spatial_artifact_path, binaural_artifact_path, warning_summary, "
        "output_sample_rate, output_channel_count, output_duration_seconds, "
        "inference_solver, inference_solver_steps, sampling_order, generation_seed, mix_style_values, mix_style_label "
        "FROM generation_jobs "
        "WHERE status NOT IN ('Prepared', 'Running') "
        "ORDER BY updated_at_ms DESC, id DESC";
    if (offset.has_value() && limit.has_value())
    {
        sql += " LIMIT ? OFFSET ?;";
    }
    else
    {
        sql += ";";
    }

    auto statement = Prepare(db.get(), sql.c_str());
    if (offset.has_value() && limit.has_value())
    {
        if (sqlite3_bind_int64(statement.get(), 1, static_cast<sqlite3_int64>(*limit)) != SQLITE_OK ||
            sqlite3_bind_int64(statement.get(), 2, static_cast<sqlite3_int64>(*offset)) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db.get()));
        }
    }

    std::vector<Stereo2Spatial::GenerationJobHistoryEntry> history;
    if (limit.has_value())
    {
        history.reserve(*limit);
    }

    while (sqlite3_step(statement.get()) == SQLITE_ROW)
    {
        history.push_back(ReadGenerationJobHistoryEntry(statement.get()));
    }

    return history;
}

bool MatchesGenerationJobHistorySearch(
    Stereo2Spatial::GenerationJobHistoryEntry const& entry,
    std::wstring_view const normalizedSearchQuery)
{
    return Stereo2Spatial::MatchesShellSearchIndex(
        Stereo2Spatial::BuildShellSearchIndex(
            {
                entry.title,
                entry.summary,
                entry.pathText,
                entry.artifactSummary,
                entry.inferenceSummary,
                entry.status,
            }),
        normalizedSearchQuery);
}

std::vector<Stereo2Spatial::GenerationJobHistoryEntry> LoadGenerationJobHistoryMatchingRange(
    std::wstring_view const stateRootPath,
    std::wstring_view const searchQuery,
    std::optional<uint32_t> const offset = std::nullopt,
    std::optional<uint32_t> const limit = std::nullopt,
    size_t* const matchCount = nullptr)
{
    auto const normalizedSearchQuery = Stereo2Spatial::NormalizeShellSearchText(searchQuery);
    if (normalizedSearchQuery.empty())
    {
        if (matchCount != nullptr)
        {
            *matchCount = Stereo2Spatial::CountGenerationJobHistory(stateRootPath);
        }

        return LoadGenerationJobHistoryRange(stateRootPath, offset, limit);
    }

    auto db = OpenDatabase(stateRootPath);
    auto statement = Prepare(
        db.get(),
        "SELECT id, session_name, input_title, model_title, output_root, "
        "hrtf_title, status, status_detail, error_text, "
        "spatial_artifact_path, binaural_artifact_path, warning_summary, "
        "output_sample_rate, output_channel_count, output_duration_seconds, "
        "inference_solver, inference_solver_steps, sampling_order, generation_seed, mix_style_values, mix_style_label "
        "FROM generation_jobs "
        "WHERE status NOT IN ('Prepared', 'Running') "
        "ORDER BY updated_at_ms DESC, id DESC;");

    std::vector<Stereo2Spatial::GenerationJobHistoryEntry> history;
    if (limit.has_value())
    {
        history.reserve(*limit);
    }

    auto const matchOffset = offset.value_or(0);
    size_t totalMatches = 0;
    while (sqlite3_step(statement.get()) == SQLITE_ROW)
    {
        auto const entry = ReadGenerationJobHistoryEntry(statement.get());
        if (!MatchesGenerationJobHistorySearch(entry, normalizedSearchQuery))
        {
            continue;
        }

        if (totalMatches >= matchOffset &&
            (!limit.has_value() || history.size() < *limit))
        {
            history.push_back(entry);
        }

        ++totalMatches;
        if (limit.has_value() &&
            history.size() >= *limit &&
            matchCount == nullptr)
        {
            break;
        }
    }

    if (matchCount != nullptr)
    {
        *matchCount = totalMatches;
    }

    return history;
}
} // namespace

namespace Stereo2Spatial
{
void EnsureShellStateDatabase(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
}

int64_t InsertPreparedGenerationJob(
    std::wstring_view stateRootPath,
    PreparedGenerationJob const& job)
{
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    auto statement = Prepare(
        db.get(),
        "INSERT INTO generation_jobs ("
        "created_at_ms, updated_at_ms, session_name, input_title, input_path, "
        "model_title, model_path, model_provenance_kind, model_provenance_value, hrtf_title, hrtf_path, output_root, queue_job_id, queue_attempt, "
        "status, status_detail, error_text, inference_solver, inference_solver_steps, sampling_order, mix_style_values, mix_style_label, generation_seed"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");

    if (sqlite3_bind_int64(statement.get(), 1, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 2, nowMs) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    BindText(statement.get(), 3, job.sessionName);
    BindText(statement.get(), 4, job.inputTitle);
    BindText(statement.get(), 5, job.inputPath);
    BindText(statement.get(), 6, job.modelTitle);
    BindText(statement.get(), 7, job.modelPath);
    BindText(statement.get(), 8, job.modelProvenanceKind);
    BindText(statement.get(), 9, job.modelProvenanceValue);
    BindText(statement.get(), 10, job.hrtfTitle);
    BindText(statement.get(), 11, job.hrtfPath);
    BindText(statement.get(), 12, job.outputRoot);
    if (sqlite3_bind_int64(statement.get(), 13, job.queueJobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    if (sqlite3_bind_int64(statement.get(), 14, job.queueAttempt) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    BindText(statement.get(), 15, GenerationJobStatusToken(GenerationJobStatus::Prepared));
    BindText(statement.get(), 16, L"Queued for generation.");
    BindText(statement.get(), 17, L"");
    BindText(statement.get(), 18, job.inferenceSolver);
    if (sqlite3_bind_int64(statement.get(), 19, job.inferenceSolverSteps) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    BindText(statement.get(), 20, job.samplingOrder);
    BindText(
        statement.get(),
        21,
        MixStyleValueSerialization::Serialize(job.mixStyle));
    BindText(statement.get(), 22, job.mixStyleLabel);
    if (sqlite3_bind_int64(statement.get(), 23, job.generationSeed) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    if (sqlite3_step(statement.get()) != SQLITE_DONE)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    return sqlite3_last_insert_rowid(db.get());
}

void MarkGenerationJobRunning(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail)
{
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    auto statement = Prepare(
        db.get(),
        "UPDATE generation_jobs "
        "SET status = ?, status_detail = ?, error_text = '', "
        "started_at_ms = ?, updated_at_ms = ? "
        "WHERE id = ? AND status IN ('Prepared', 'Running');");

    BindText(statement.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Running));
    BindText(statement.get(), 2, statusDetail);
    if (sqlite3_bind_int64(statement.get(), 3, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 4, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 5, jobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    if (sqlite3_step(statement.get()) != SQLITE_DONE)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
}

void UpdateGenerationJobProgress(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view statusDetail)
{
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    auto statement = Prepare(
        db.get(),
        "UPDATE generation_jobs "
        "SET status_detail = ?, updated_at_ms = ? "
        "WHERE id = ? AND status = ?;");

    BindText(statement.get(), 1, statusDetail);
    if (sqlite3_bind_int64(statement.get(), 2, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 3, jobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    BindText(statement.get(), 4, GenerationJobStatusToken(GenerationJobStatus::Running));

    if (sqlite3_step(statement.get()) != SQLITE_DONE)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
}

void CompleteGenerationJobCompleted(
    std::wstring_view stateRootPath,
    int64_t jobId,
    GenerationJobExecutionUpdate const& update)
{
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    auto statement = Prepare(
        db.get(),
        "UPDATE generation_jobs "
        "SET status = ?, status_detail = ?, error_text = '', spatial_artifact_path = ?, "
        "binaural_artifact_path = ?, warning_summary = ?, "
        "input_sample_rate = ?, input_channel_count = ?, input_frame_count = ?, input_duration_seconds = ?, "
        "output_sample_rate = ?, output_channel_count = ?, output_frame_count = ?, output_duration_seconds = ?, "
        "finished_at_ms = ?, updated_at_ms = ? "
        "WHERE id = ? AND status IN ('Prepared', 'Running');");

    BindText(statement.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Completed));
    BindText(statement.get(), 2, update.statusDetail);
    BindText(statement.get(), 3, update.spatialArtifactPath);
    BindText(statement.get(), 4, update.binauralArtifactPath);
    BindText(statement.get(), 5, update.warningSummary);
    if (sqlite3_bind_int64(statement.get(), 6, update.inputSampleRate) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 7, update.inputChannelCount) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 8, update.inputFrameCount) != SQLITE_OK ||
        sqlite3_bind_double(statement.get(), 9, update.inputDurationSeconds) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 10, update.outputSampleRate) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 11, update.outputChannelCount) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 12, update.outputFrameCount) != SQLITE_OK ||
        sqlite3_bind_double(statement.get(), 13, update.outputDurationSeconds) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 14, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 15, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 16, jobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    if (sqlite3_step(statement.get()) != SQLITE_DONE)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
}

void FailGenerationJob(
    std::wstring_view stateRootPath,
    int64_t jobId,
    std::wstring_view errorText)
{
    auto db = OpenDatabase(stateRootPath);
    auto const nowMs = CurrentTimeMs();

    auto statement = Prepare(
        db.get(),
        "UPDATE generation_jobs "
        "SET status = ?, status_detail = '', error_text = ?, "
        "finished_at_ms = ?, updated_at_ms = ? "
        "WHERE id = ? AND status IN ('Prepared', 'Running');");

    BindText(statement.get(), 1, GenerationJobStatusToken(GenerationJobStatus::Failed));
    BindText(statement.get(), 2, errorText);
    if (sqlite3_bind_int64(statement.get(), 3, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 4, nowMs) != SQLITE_OK ||
        sqlite3_bind_int64(statement.get(), 5, jobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }

    if (sqlite3_step(statement.get()) != SQLITE_DONE)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
}

std::vector<ActiveGenerationJobSnapshot> LoadActiveGenerationJobs(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto statement = Prepare(
        db.get(),
        "SELECT id, queue_job_id, queue_attempt, session_name, status "
        "FROM generation_jobs "
        "WHERE status IN ('Prepared', 'Running') "
        "ORDER BY id ASC;");

    std::vector<ActiveGenerationJobSnapshot> jobs;
    while (sqlite3_step(statement.get()) == SQLITE_ROW)
    {
        ActiveGenerationJobSnapshot job;
        job.jobId = sqlite3_column_int64(statement.get(), 0);
        job.queueJobId = sqlite3_column_int64(statement.get(), 1);
        job.queueAttempt = sqlite3_column_int64(statement.get(), 2);
        job.title = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement.get(), 3)));
        job.status = Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement.get(), 4)));
        jobs.push_back(std::move(job));
    }

    return jobs;
}

size_t CountGenerationJobHistory(std::wstring_view stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto statement = Prepare(
        db.get(),
        "SELECT COUNT(*) "
        "FROM generation_jobs "
        "WHERE status NOT IN ('Prepared', 'Running');");
    if (sqlite3_step(statement.get()) != SQLITE_ROW)
    {
        return 0;
    }

    return static_cast<size_t>(sqlite3_column_int64(statement.get(), 0));
}

size_t CountGenerationJobHistoryMatching(
    std::wstring_view const stateRootPath,
    std::wstring_view const searchQuery)
{
    size_t matchCount = 0;
    auto ignored = LoadGenerationJobHistoryMatchingRange(
        stateRootPath,
        searchQuery,
        0,
        0,
        &matchCount);
    (void)ignored;
    return matchCount;
}

std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistory(std::wstring_view stateRootPath)
{
    return LoadGenerationJobHistoryRange(stateRootPath);
}

std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryMatching(
    std::wstring_view const stateRootPath,
    std::wstring_view const searchQuery)
{
    return LoadGenerationJobHistoryMatchingRange(
        stateRootPath,
        searchQuery);
}

std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryPage(
    std::wstring_view stateRootPath,
    uint32_t const offset,
    uint32_t const limit)
{
    if (limit == 0)
    {
        return {};
    }

    return LoadGenerationJobHistoryRange(stateRootPath, offset, limit);
}

std::vector<GenerationJobHistoryEntry> LoadGenerationJobHistoryMatchingPage(
    std::wstring_view const stateRootPath,
    std::wstring_view const searchQuery,
    uint32_t const offset,
    uint32_t const limit)
{
    if (limit == 0)
    {
        return {};
    }

    return LoadGenerationJobHistoryMatchingRange(
        stateRootPath,
        searchQuery,
        offset,
        limit);
}

bool DeleteGenerationJobHistoryEntry(
    std::wstring_view const stateRootPath,
    int64_t const jobId)
{
    if (jobId == 0)
    {
        throw std::runtime_error("The selected history item is invalid.");
    }

    auto db = OpenDatabase(stateRootPath);
    auto remove = Prepare(
        db.get(),
        "DELETE FROM generation_jobs "
        "WHERE id = ? AND status NOT IN ('Prepared', 'Running');");
    if (sqlite3_bind_int64(remove.get(), 1, jobId) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
    StepDone(remove, db.get());
    return sqlite3_changes(db.get()) > 0;
}

size_t ClearGenerationJobHistory(std::wstring_view const stateRootPath)
{
    auto db = OpenDatabase(stateRootPath);
    auto remove = Prepare(
        db.get(),
        "DELETE FROM generation_jobs "
        "WHERE status NOT IN ('Prepared', 'Running');");
    StepDone(remove, db.get());
    return static_cast<size_t>(sqlite3_changes(db.get()));
}
} // namespace Stereo2Spatial
