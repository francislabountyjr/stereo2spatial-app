#include "TestSupport.h"

#include "GenerationHistoryDatabase.h"
#include "LibraryStateDatabase.h"
#include "Shell/Catalog/CatalogLoader.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <memory>

#include <winrt/base.h>
#include <winsqlite/winsqlite3.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;
namespace HistoryDb = Stereo2Spatial::GenerationHistoryDatabase;
using RawDbHandle = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

void ExecuteRawSql(sqlite3* db, char const* sql)
{
    char* errorMessage = nullptr;
    auto const result = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);
    if (result != SQLITE_OK)
    {
        std::string message = errorMessage != nullptr ? errorMessage : "SQLite execution failed.";
        sqlite3_free(errorMessage);
        throw std::runtime_error(message);
    }
}

RawDbHandle OpenRawDatabase(fs::path const& stateRoot)
{
    sqlite3* rawDb = nullptr;
    auto const path = stateRoot / L"library.sqlite3";
    auto const utf8Path = winrt::to_string(winrt::hstring(path.native()));
    auto const openResult = sqlite3_open_v2(
        utf8Path.c_str(),
        &rawDb,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr);
    RawDbHandle db(rawDb, sqlite3_close);
    if (openResult != SQLITE_OK || !db)
    {
        auto const message = rawDb != nullptr ? sqlite3_errmsg(rawDb) : "Failed to open SQLite database.";
        throw std::runtime_error(message);
    }

    sqlite3_extended_result_codes(db.get(), 1);
    return db;
}

std::vector<Stereo2Spatial::LibraryTrackSnapshot> SeedLibraryWithTracks(
    fs::path const& stateRoot,
    fs::path const& musicRoot,
    std::initializer_list<std::wstring_view> trackNames)
{
    for (auto const& trackName : trackNames)
    {
        Stereo2Spatial::Tests::EnsureFile(musicRoot / L"Album" / (std::wstring(trackName) + L".wav"));
    }

    Stereo2Spatial::EnsureLibraryStateDatabase(stateRoot.wstring());
    Stereo2Spatial::AddLibraryRoot(stateRoot.wstring(), musicRoot.wstring());
    return Stereo2Spatial::LoadLibraryTracks(stateRoot.wstring());
}

HistoryDb::PreparedJob MakePreparedJob(
    fs::path const& stateRoot,
    std::wstring_view sessionName)
{
    HistoryDb::PreparedJob job;
    job.sessionName = std::wstring(sessionName);
    job.inputTitle = L"Input Track";
    job.inputPath = (stateRoot / L"inputs" / L"input.wav").wstring();
    job.modelTitle = L"Production Bundle";
    job.modelPath = (stateRoot / L"models" / L"bundle").wstring();
    job.hrtfTitle = L"Included HRTF";
    job.hrtfPath = (stateRoot / L"BundledHrtf" / L"hrir_l2702_714").wstring();
    job.outputRoot = (stateRoot / L"outputs" / sessionName).wstring();
    return job;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellCatalogLoaderTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(LoadLibraryAndHistoryPagesReturnTypedSnapshots)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(LoadLibraryAndHistorySearchPagesReturnFilteredSnapshots)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(LoadLibraryAndHistoryPagesReturnTypedSnapshots){
                                    TemporaryDirectory temp(L"shell_catalog_loader_pages");
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";

fs::create_directories(stateRoot);
SeedLibraryWithTracks(
    stateRoot,
    musicRoot,
    {L"Alpha Track", L"Beta Track", L"Needle Track"});

HistoryDb::EnsureDatabase(stateRoot.wstring());
for (auto const& sessionName : {L"alpha-history", L"beta-history", L"needle-history"})
{
    auto job = MakePreparedJob(stateRoot, sessionName);
    auto const jobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), job);
    HistoryDb::FailJob(stateRoot.wstring(), jobId, L"Intentional test failure.");
}

auto const trackPage = ShellCatalogLoader::LoadLibraryTrackPage(
    stateRoot.wstring(),
    {},
    1,
    1);
Assert::AreEqual(3, static_cast<int>(trackPage.totalCount));
Assert::AreEqual(1, static_cast<int>(trackPage.tracks.size()));
Assert::AreEqual(L"Beta Track", trackPage.tracks.front().title.c_str());

auto const historyPage = ShellCatalogLoader::LoadHistoryJobPage(
    stateRoot.wstring(),
    L"",
    1,
    1);
Assert::AreEqual(3, static_cast<int>(historyPage.totalCount));
Assert::AreEqual(1, static_cast<int>(historyPage.historyJobs.size()));
Assert::AreEqual(L"beta-history", historyPage.historyJobs.front().title.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(LoadLibraryAndHistorySearchPagesReturnFilteredSnapshots)
{
    TemporaryDirectory temp(L"shell_catalog_loader_search_pages");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";

    fs::create_directories(stateRoot);
    auto const tracks = SeedLibraryWithTracks(
        stateRoot,
        musicRoot,
        {L"Alpha Track", L"Beta Track", L"Needle Track"});
    Assert::AreEqual(3, static_cast<int>(tracks.size()));

    auto db = OpenRawDatabase(stateRoot);
    ExecuteRawSql(
        db.get(),
        "UPDATE library_tracks "
        "SET has_spatial = 0, has_binaural = 1, generation_state = 'generated' "
        "WHERE title = 'Needle Track';");

    HistoryDb::EnsureDatabase(stateRoot.wstring());
    for (auto const& sessionName : {L"alpha-history", L"beta-history", L"needle-history"})
    {
        auto job = MakePreparedJob(stateRoot, sessionName);
        auto const jobId = HistoryDb::InsertPreparedJob(stateRoot.wstring(), job);
        HistoryDb::FailJob(stateRoot.wstring(), jobId, L"Intentional test failure.");
    }

    ShellViewProjectionOptions projectionOptions;
    projectionOptions.searchQuery = L"binaural ready";
    projectionOptions.autoDeleteSpatialArtifactEnabled = true;

    auto const trackPage = ShellCatalogLoader::LoadLibraryTrackPage(
        stateRoot.wstring(),
        projectionOptions,
        0,
        2);
    Assert::AreEqual(1, static_cast<int>(trackPage.totalCount));
    Assert::AreEqual(1, static_cast<int>(trackPage.tracks.size()));
    Assert::AreEqual(L"Needle Track", trackPage.tracks.front().title.c_str());

    auto const historyPage = ShellCatalogLoader::LoadHistoryJobPage(
        stateRoot.wstring(),
        L"needle",
        0,
        2);
    Assert::AreEqual(1, static_cast<int>(historyPage.totalCount));
    Assert::AreEqual(1, static_cast<int>(historyPage.historyJobs.size()));
    Assert::AreEqual(L"needle-history", historyPage.historyJobs.front().title.c_str());
    Assert::IsTrue(historyPage.historyJobs.front().jobId > 0);
}
}
;
}
