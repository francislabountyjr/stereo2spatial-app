#pragma once

#include "App/State/StateRootIsolation.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

#include <winrt/base.h>

#include <winsqlite/winsqlite3.h>

namespace Stereo2Spatial::Sqlite
{
namespace fs = std::filesystem;

using DbHandle = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using StatementHandle = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

inline fs::path SharedStateDatabasePath(std::wstring_view stateRootPath)
{
    // Library and shell state share one SQLite file so both surfaces read and update the
    // same transactional app-state store.
    return fs::path(stateRootPath) / L"library.sqlite3";
}

inline std::string WideToUtf8(std::wstring_view text)
{
    return winrt::to_string(winrt::hstring(text));
}

inline std::wstring Utf8ToWide(char const* text)
{
    if (text == nullptr)
    {
        return {};
    }

    auto const value = winrt::to_hstring(text);
    return std::wstring(value.c_str(), value.size());
}

inline std::runtime_error MakeSqliteException(
    sqlite3* db,
    int resultCode,
    char const* fallbackMessage = "SQLite operation failed.")
{
    auto const primaryCode = resultCode & 0xFF;
    if (primaryCode == SQLITE_BUSY || primaryCode == SQLITE_LOCKED)
    {
        return std::runtime_error(::Stereo2Spatial::StateRootContentionErrorMessageUtf8());
    }

    auto const* message = db != nullptr ? sqlite3_errmsg(db) : fallbackMessage;
    return std::runtime_error(message != nullptr ? message : fallbackMessage);
}

inline StatementHandle Prepare(sqlite3* db, char const* sql)
{
    sqlite3_stmt* statement = nullptr;
    auto const result = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
    if (result != SQLITE_OK)
    {
        throw MakeSqliteException(db, result);
    }

    return StatementHandle(statement, sqlite3_finalize);
}

inline void Execute(sqlite3* db, char const* sql)
{
    char* errorMessage = nullptr;
    auto const result = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);
    if (result != SQLITE_OK)
    {
        std::string message = errorMessage != nullptr ? errorMessage : "SQLite execution failed.";
        sqlite3_free(errorMessage);
        throw MakeSqliteException(db, result, message.c_str());
    }
}

inline void StepDone(StatementHandle const& statement, sqlite3* db)
{
    auto const result = sqlite3_step(statement.get());
    if (result != SQLITE_DONE)
    {
        throw MakeSqliteException(db, result);
    }
}

inline void ConfigureBusyTimeout(sqlite3* db)
{
    constexpr int kBusyTimeoutMs = 1500;
    auto const result = sqlite3_busy_timeout(db, kBusyTimeoutMs);
    if (result != SQLITE_OK)
    {
        throw MakeSqliteException(db, result);
    }
}

inline void BindText(sqlite3_stmt* statement, int index, std::wstring_view value)
{
    auto const utf8 = WideToUtf8(value);
    auto const result = sqlite3_bind_text(statement, index, utf8.c_str(), -1, SQLITE_TRANSIENT);
    if (result != SQLITE_OK)
    {
        throw MakeSqliteException(sqlite3_db_handle(statement), result);
    }
}

inline std::wstring ColumnText(sqlite3_stmt* statement, int columnIndex)
{
    return Utf8ToWide(reinterpret_cast<char const*>(sqlite3_column_text(statement, columnIndex)));
}

inline bool TableHasColumn(sqlite3* db, char const* tableName, std::string_view columnName)
{
    auto statement = Prepare(db, ("PRAGMA table_info(" + std::string(tableName) + ");").c_str());
    while (sqlite3_step(statement.get()) == SQLITE_ROW)
    {
        auto const* existingName = reinterpret_cast<char const*>(sqlite3_column_text(statement.get(), 1));
        if (existingName != nullptr && columnName == existingName)
        {
            return true;
        }
    }

    return false;
}

inline bool EnsureColumn(
    sqlite3* db,
    char const* tableName,
    std::string_view columnName,
    char const* columnDefinition)
{
    if (TableHasColumn(db, tableName, columnName))
    {
        return false;
    }

    Execute(
        db,
        ("ALTER TABLE " + std::string(tableName) + " ADD COLUMN " + std::string(columnDefinition) + ";").c_str());
    return true;
}

inline bool TableExists(sqlite3* db, char const* tableName)
{
    auto statement = Prepare(
        db,
        "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ? LIMIT 1;");
    auto const bindResult = sqlite3_bind_text(statement.get(), 1, tableName, -1, SQLITE_TRANSIENT);
    if (bindResult != SQLITE_OK)
    {
        throw MakeSqliteException(db, bindResult);
    }

    return sqlite3_step(statement.get()) == SQLITE_ROW;
}

inline void EnsureSchemaVersionsTable(sqlite3* db)
{
    Execute(
        db,
        "CREATE TABLE IF NOT EXISTS schema_versions ("
        "component TEXT PRIMARY KEY,"
        "version INTEGER NOT NULL"
        ");");
}

inline std::optional<int> LoadSchemaVersion(sqlite3* db, std::string_view component)
{
    auto statement = Prepare(
        db,
        "SELECT version FROM schema_versions WHERE component = ?;");
    auto const componentText = std::string(component);
    auto const bindResult = sqlite3_bind_text(
        statement.get(),
        1,
        componentText.c_str(),
        -1,
        SQLITE_TRANSIENT);
    if (bindResult != SQLITE_OK)
    {
        throw MakeSqliteException(db, bindResult);
    }

    if (sqlite3_step(statement.get()) != SQLITE_ROW)
    {
        return std::nullopt;
    }

    return sqlite3_column_int(statement.get(), 0);
}

inline void StoreSchemaVersion(sqlite3* db, std::string_view component, int version)
{
    auto statement = Prepare(
        db,
        "INSERT INTO schema_versions(component, version) VALUES(?, ?) "
        "ON CONFLICT(component) DO UPDATE SET version = excluded.version;");
    auto const componentText = std::string(component);
    auto const bindComponentResult = sqlite3_bind_text(
        statement.get(),
        1,
        componentText.c_str(),
        -1,
        SQLITE_TRANSIENT);
    if (bindComponentResult != SQLITE_OK)
    {
        throw MakeSqliteException(db, bindComponentResult);
    }

    auto const bindVersionResult = sqlite3_bind_int(statement.get(), 2, version);
    if (bindVersionResult != SQLITE_OK)
    {
        throw MakeSqliteException(db, bindVersionResult);
    }

    StepDone(statement, db);
}

template <typename TAction>
inline decltype(auto) ExecuteImmediateTransaction(sqlite3* db, TAction&& action)
{
    Execute(db, "BEGIN IMMEDIATE TRANSACTION;");

    try
    {
        if constexpr (std::is_void_v<std::invoke_result_t<TAction&>>)
        {
            std::invoke(std::forward<TAction>(action));
            Execute(db, "COMMIT;");
        }
        else
        {
            decltype(auto) result = std::invoke(std::forward<TAction>(action));
            Execute(db, "COMMIT;");
            return result;
        }
    }
    catch (...)
    {
        try
        {
            Execute(db, "ROLLBACK;");
        }
        catch (...)
        {
        }

        throw;
    }
}

inline DbHandle OpenDatabasePath(fs::path const& path, int flags)
{
    std::error_code error;
    fs::create_directories(path.parent_path(), error);

    sqlite3* rawDb = nullptr;
    auto const utf8Path = WideToUtf8(path.native());
    auto const openResult = sqlite3_open_v2(
        utf8Path.c_str(),
        &rawDb,
        flags,
        nullptr);

    DbHandle db(rawDb, sqlite3_close);
    if (openResult != SQLITE_OK || !db)
    {
        throw MakeSqliteException(rawDb, openResult, "Failed to open SQLite database.");
    }

    sqlite3_extended_result_codes(db.get(), 1);
    ConfigureBusyTimeout(db.get());
    return db;
}
} // namespace Stereo2Spatial::Sqlite
