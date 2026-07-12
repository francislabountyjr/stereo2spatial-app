#include "Shell/Library/LibrarySelectionCoordinator.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibrarySelectionCoordinatorTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(SelectedTrackPresentationUsesBrowseSummaryFallbacks)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(SelectionSummaryAndQueueabilityReflectPolicy)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(DirectBinauralSelectionIgnoresLegacyArtifactPolicy)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(DeleteAffordancesOnlyExposeExistingArtifacts)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(SelectedTrackPresentationUsesBrowseSummaryFallbacks){
                                                            auto const details = ::Stereo2Spatial::ShellSelectedLibraryTrackDetails{
                                                                .title = L"Atlas",
                                                                .browseSummary = L"Artist | Album",
                                                                .summary = L"48 kHz | 24-bit | 2 ch",
                                                                .pathText = LR"(E:\music\atlas.wav)",
                                                                .badgeText = L"Ready",
                                                            };

Assert::AreEqual(
    L"Atlas",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackTitle(details).c_str());
Assert::AreEqual(
    L"Artist | Album",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackSummary(details).c_str());
Assert::AreEqual(
    L"48 kHz | 24-bit | 2 ch",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackTechnicalSummary(details).c_str());
Assert::AreEqual(
    LR"(E:\music\atlas.wav)",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackPath(details).c_str());
Assert::AreEqual(
    L"Ready",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackBadge(details).c_str());

Assert::AreEqual(
    L"Select a track to see playback details.",
    ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectedTrackSummary(std::nullopt).c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(SelectionSummaryAndQueueabilityReflectPolicy)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 1,
            .hasSpatial = false,
            .hasBinaural = false,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .hasSpatial = true,
            .hasBinaural = true,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 3,
            .hasSpatial = false,
            .hasBinaural = true,
            .canQueueGeneration = false,
        },
    };
    std::vector<int64_t> selectedTrackIds{1, 2, 3};

    auto const summary = ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectionSummary(
        tracks,
        selectedTrackIds,
        false,
        false);
    Assert::AreEqual(
        L"3 selected | 1 need work | 1 have 7.1.4 | 2 have binaural",
        summary.c_str());

    Assert::IsTrue(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
        tracks,
        selectedTrackIds,
        false,
        false));
    Assert::IsFalse(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
        tracks,
        std::vector<int64_t>{2, 3},
        false,
        false));
}

TEST_METHOD(DirectBinauralSelectionIgnoresLegacyArtifactPolicy)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 1,
            .hasSpatial = true,
            .hasBinaural = false,
            .canQueueGeneration = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 2,
            .hasSpatial = false,
            .hasBinaural = true,
            .canQueueGeneration = true,
        },
    };
    std::vector<int64_t> selectedTrackIds{1, 2};

    auto const summary = ::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectionSummary(
        tracks,
        selectedTrackIds,
        true,
        true,
        s2s::model::SpatialOutputMode::DirectBinaural);
    Assert::AreEqual(
        L"2 selected | 1 need direct binaural | 1 have binaural",
        summary.c_str());
    Assert::IsTrue(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
        tracks,
        selectedTrackIds,
        true,
        true,
        s2s::model::SpatialOutputMode::DirectBinaural));
    Assert::IsFalse(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
        tracks,
        std::vector<int64_t>{2},
        true,
        true,
        s2s::model::SpatialOutputMode::DirectBinaural));
}

TEST_METHOD(DeleteAffordancesOnlyExposeExistingArtifacts)
{
    std::vector<::Stereo2Spatial::LibraryTrackSnapshot> tracks{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .hasSpatial = false,
            .hasBinaural = true,
        },
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 8,
            .hasSpatial = true,
            .hasBinaural = false,
        },
    };

    Assert::IsTrue(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedSpatialArtifacts(
        tracks,
        std::vector<int64_t>{8}));
    Assert::IsFalse(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedSpatialArtifacts(
        tracks,
        std::vector<int64_t>{7}));

    Assert::IsTrue(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedBinauralArtifacts(
        tracks,
        std::vector<int64_t>{7}));
    Assert::IsFalse(::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedBinauralArtifacts(
        tracks,
        std::vector<int64_t>{8}));
}
}
;
}
