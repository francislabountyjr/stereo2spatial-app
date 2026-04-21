#pragma once

#include "SqliteUtils.h"

#include <cstdint>
#include <string>
#include <string_view>

#include <winsqlite/winsqlite3.h>

namespace Stereo2Spatial::Detail::LibraryStateDatabase
{
using DbHandle = Sqlite::DbHandle;
using Sqlite::BindText;
using Sqlite::ColumnText;
using Sqlite::ExecuteImmediateTransaction;
using Sqlite::Prepare;
using Sqlite::StepDone;

DbHandle OpenDatabase(std::wstring_view stateRootPath, bool* schemaChanged = nullptr);
int64_t CurrentTimeMs();
void RebuildLibraryTrackSearchEntry(sqlite3* db, int64_t trackId);
void RebuildLibraryTrackSearchEntriesForRoot(sqlite3* db, int64_t rootId);
void RebuildAllLibraryTrackSearchEntries(sqlite3* db);
std::wstring TrackGenerationStateForOutputs(bool hasSpatial, bool hasBinaural);
} // namespace Stereo2Spatial::Detail::LibraryStateDatabase
