#include "pch.h"

#include "Diagnostics/DiagnosticsService.h"
#include "App/Recovery/InterruptedWorkloadRecovery.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>
#include <winrt/base.h>

namespace
{
namespace fs = std::filesystem;
using nlohmann::json;

std::mutex& BreadcrumbMutex()
{
    static std::mutex mutex;
    return mutex;
}

fs::path BreadcrumbDocumentPath(std::wstring_view const stateRootPath)
{
    return fs::path(stateRootPath) / L"runtime" / L"active_workloads.json";
}

std::string Narrow(std::wstring_view const value)
{
    return winrt::to_string(winrt::hstring{value});
}

std::wstring Widen(std::string_view const value)
{
    auto const wide = winrt::to_hstring(value);
    return std::wstring(wide.c_str(), wide.size());
}

std::vector<Stereo2Spatial::ActiveWorkloadBreadcrumb> LoadBreadcrumbsLocked(
    fs::path const& documentPath)
{
    if (!fs::exists(documentPath))
    {
        return {};
    }

    std::ifstream stream(documentPath, std::ios::binary);
    if (!stream.is_open())
    {
        throw std::runtime_error("Failed to open the interrupted workload breadcrumb document.");
    }

    json document;
    stream >> document;
    auto const entries = document.value("active_workloads", json::array());
    if (!entries.is_array())
    {
        throw std::runtime_error("Interrupted workload breadcrumb document was invalid.");
    }

    std::vector<Stereo2Spatial::ActiveWorkloadBreadcrumb> breadcrumbs;
    breadcrumbs.reserve(entries.size());
    for (auto const& entry : entries)
    {
        if (!entry.is_object())
        {
            continue;
        }

        Stereo2Spatial::ActiveWorkloadBreadcrumb breadcrumb;
        breadcrumb.workloadId = Widen(entry.value("workload_id", std::string{}));
        breadcrumb.kind = Widen(entry.value("kind", std::string{}));
        breadcrumb.driver = Widen(entry.value("driver", std::string{}));
        breadcrumb.title = Widen(entry.value("title", std::string{}));
        breadcrumb.path = Widen(entry.value("path", std::string{}));
        if (breadcrumb.workloadId.empty() || breadcrumb.kind.empty())
        {
            continue;
        }

        breadcrumbs.push_back(std::move(breadcrumb));
    }

    return breadcrumbs;
}

void SaveBreadcrumbsLocked(
    fs::path const& documentPath,
    std::vector<Stereo2Spatial::ActiveWorkloadBreadcrumb> const& breadcrumbs)
{
    std::error_code error;
    if (breadcrumbs.empty())
    {
        fs::remove(documentPath, error);
        return;
    }

    fs::create_directories(documentPath.parent_path(), error);
    if (error)
    {
        throw std::runtime_error("Failed to create the interrupted workload breadcrumb directory.");
    }

    json document;
    document["version"] = 1;
    document["active_workloads"] = json::array();
    for (auto const& breadcrumb : breadcrumbs)
    {
        document["active_workloads"].push_back(
            {
                {"workload_id", Narrow(breadcrumb.workloadId)},
                {"kind", Narrow(breadcrumb.kind)},
                {"driver", Narrow(breadcrumb.driver)},
                {"title", Narrow(breadcrumb.title)},
                {"path", Narrow(breadcrumb.path)},
            });
    }

    auto temporaryPath = documentPath;
    temporaryPath += L".tmp";

    {
        std::ofstream stream(temporaryPath, std::ios::binary | std::ios::trunc);
        if (!stream.is_open())
        {
            throw std::runtime_error("Failed to create the interrupted workload breadcrumb document.");
        }

        auto const serialized = document.dump(2);
        stream.write(serialized.data(), static_cast<std::streamsize>(serialized.size()));
        if (!stream.good())
        {
            throw std::runtime_error("Failed while writing the interrupted workload breadcrumb document.");
        }
    }

    error.clear();
    fs::remove(documentPath, error);
    error.clear();
    fs::rename(temporaryPath, documentPath, error);
    if (error)
    {
        fs::remove(temporaryPath, error);
        throw std::runtime_error("Failed to publish the interrupted workload breadcrumb document.");
    }
}

void ClearActiveWorkloadBreadcrumbLocked(
    std::wstring_view const stateRootPath,
    std::wstring_view const workloadId)
{
    std::lock_guard const lock(BreadcrumbMutex());
    auto const documentPath = BreadcrumbDocumentPath(stateRootPath);
    auto breadcrumbs = LoadBreadcrumbsLocked(documentPath);
    auto const newEnd = std::remove_if(
        breadcrumbs.begin(),
        breadcrumbs.end(),
        [&](Stereo2Spatial::ActiveWorkloadBreadcrumb const& current)
        {
            return current.workloadId == workloadId;
        });
    if (newEnd == breadcrumbs.end())
    {
        return;
    }

    breadcrumbs.erase(newEnd, breadcrumbs.end());
    SaveBreadcrumbsLocked(documentPath, breadcrumbs);
}

void ClearAllActiveWorkloadBreadcrumbsLocked(std::wstring_view const stateRootPath)
{
    std::lock_guard const lock(BreadcrumbMutex());
    SaveBreadcrumbsLocked(BreadcrumbDocumentPath(stateRootPath), {});
}

Stereo2Spatial::InterruptedWorkloadRecoverySummary BuildSummary(
    std::vector<Stereo2Spatial::ActiveWorkloadBreadcrumb> breadcrumbs)
{
    Stereo2Spatial::InterruptedWorkloadRecoverySummary summary;
    summary.breadcrumbs = std::move(breadcrumbs);
    for (auto const& breadcrumb : summary.breadcrumbs)
    {
        if (breadcrumb.kind == L"generation")
        {
            ++summary.generationCount;
        }
        else if (breadcrumb.kind == L"playback")
        {
            ++summary.playbackCount;
        }
    }

    return summary;
}
} // namespace

namespace Stereo2Spatial
{
ScopedActiveWorkloadBreadcrumb::ScopedActiveWorkloadBreadcrumb(
    std::wstring_view const stateRootPath,
    ActiveWorkloadBreadcrumb const& breadcrumb)
    : m_stateRootPath(stateRootPath),
      m_workloadId(breadcrumb.workloadId)
{
    RecordActiveWorkloadBreadcrumb(stateRootPath, breadcrumb);
    m_active = true;
}

ScopedActiveWorkloadBreadcrumb::~ScopedActiveWorkloadBreadcrumb() noexcept
{
    Clear();
}

ScopedActiveWorkloadBreadcrumb::ScopedActiveWorkloadBreadcrumb(
    ScopedActiveWorkloadBreadcrumb&& other) noexcept
    : m_stateRootPath(std::move(other.m_stateRootPath)),
      m_workloadId(std::move(other.m_workloadId)),
      m_active(other.m_active)
{
    other.m_active = false;
}

ScopedActiveWorkloadBreadcrumb& ScopedActiveWorkloadBreadcrumb::operator=(
    ScopedActiveWorkloadBreadcrumb&& other) noexcept
{
    if (this != &other)
    {
        Clear();
        m_stateRootPath = std::move(other.m_stateRootPath);
        m_workloadId = std::move(other.m_workloadId);
        m_active = other.m_active;
        other.m_active = false;
    }

    return *this;
}

void ScopedActiveWorkloadBreadcrumb::Clear() noexcept
{
    if (!m_active)
    {
        return;
    }

    ClearActiveWorkloadBreadcrumb(m_stateRootPath, m_workloadId);
    m_active = false;
}

void RecordActiveWorkloadBreadcrumb(
    std::wstring_view const stateRootPath,
    ActiveWorkloadBreadcrumb const& breadcrumb)
{
    if (stateRootPath.empty() ||
        breadcrumb.workloadId.empty() ||
        breadcrumb.kind.empty())
    {
        throw std::runtime_error("Interrupted workload breadcrumbs require a state root, workload id, and kind.");
    }

    std::lock_guard const lock(BreadcrumbMutex());
    auto const documentPath = BreadcrumbDocumentPath(stateRootPath);
    auto breadcrumbs = LoadBreadcrumbsLocked(documentPath);
    auto const existing = std::find_if(
        breadcrumbs.begin(),
        breadcrumbs.end(),
        [&](ActiveWorkloadBreadcrumb const& current)
        {
            return current.workloadId == breadcrumb.workloadId;
        });
    if (existing == breadcrumbs.end())
    {
        breadcrumbs.push_back(breadcrumb);
    }
    else
    {
        *existing = breadcrumb;
    }

    SaveBreadcrumbsLocked(documentPath, breadcrumbs);
}

void ClearActiveWorkloadBreadcrumb(
    std::wstring_view const stateRootPath,
    std::wstring_view const workloadId) noexcept
{
    if (stateRootPath.empty() || workloadId.empty())
    {
        return;
    }

    try
    {
        ClearActiveWorkloadBreadcrumbLocked(stateRootPath, workloadId);
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"workload.breadcrumb_clear_failed",
            L"Failed to clear an interrupted workload breadcrumb.",
            error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"workload.breadcrumb_clear_failed",
            L"Failed to clear an interrupted workload breadcrumb.");
    }
}

void ClearAllActiveWorkloadBreadcrumbs(std::wstring_view const stateRootPath) noexcept
{
    if (stateRootPath.empty())
    {
        return;
    }

    try
    {
        ClearAllActiveWorkloadBreadcrumbsLocked(stateRootPath);
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"workload.breadcrumb_clear_all_failed",
            L"Failed to clear interrupted workload breadcrumbs.",
            error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"workload.breadcrumb_clear_all_failed",
            L"Failed to clear interrupted workload breadcrumbs.");
    }
}

InterruptedWorkloadRecoverySummary ConsumeInterruptedWorkloadBreadcrumbs(
    std::wstring_view const stateRootPath)
{
    if (stateRootPath.empty())
    {
        return {};
    }

    std::lock_guard const lock(BreadcrumbMutex());
    auto const documentPath = BreadcrumbDocumentPath(stateRootPath);
    auto breadcrumbs = LoadBreadcrumbsLocked(documentPath);
    if (!breadcrumbs.empty())
    {
        SaveBreadcrumbsLocked(documentPath, {});
    }

    return BuildSummary(std::move(breadcrumbs));
}

std::wstring BuildInterruptedWorkloadRecoveryUserSummary(
    InterruptedWorkloadRecoverySummary const& summary)
{
    if (summary.empty())
    {
        return {};
    }

    if (summary.generationCount > 0 && summary.playbackCount > 0)
    {
        return L"The previous session ended while generation and playback were active. Startup recovered interrupted workload state.";
    }

    if (summary.generationCount > 0)
    {
        return L"The previous session ended while generation was active. Startup recovered interrupted workload state.";
    }

    return L"The previous session ended while playback was active. Startup recovered interrupted workload state.";
}

std::wstring BuildInterruptedWorkloadRecoveryLogDetails(
    InterruptedWorkloadRecoverySummary const& summary)
{
    std::wostringstream stream;
    stream << L"generation_count=" << summary.generationCount
           << L"; playback_count=" << summary.playbackCount
           << L"; workloads=";
    for (size_t index = 0; index < summary.breadcrumbs.size(); ++index)
    {
        auto const& breadcrumb = summary.breadcrumbs[index];
        if (index > 0)
        {
            stream << L'|';
        }

        stream << breadcrumb.kind;
        if (!breadcrumb.driver.empty())
        {
            stream << L':' << breadcrumb.driver;
        }
        if (!breadcrumb.title.empty())
        {
            stream << L':' << breadcrumb.title;
        }
    }

    return stream.str();
}
} // namespace Stereo2Spatial
