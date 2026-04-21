#include "TestSupport.h"

#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(HuggingFaceSnapshotContractTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(NormalizeHuggingFaceRepositorySnapshotTrimsNormalizesAndSortsFiles)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(NormalizeHuggingFaceRepositorySnapshotRejectsDuplicateAndCollidingFilePaths)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(NormalizeHuggingFaceRepositorySnapshotTrimsNormalizesAndSortsFiles){
                                    HuggingFaceRepositorySnapshot snapshot;
snapshot.repositoryType = HuggingFaceRepositoryType::Model;
snapshot.repoId = L" francislabounty/stereo2spatial-v1 ";
snapshot.revision = L" fe6683ab883474fabd38e83cbbdd6f72fbf5c903 ";
snapshot.files = {
    {L"vae\\ear_vae_v2_48k.pyt", 33},
    {L"./config.json", 11},
    {L"vae/ear_vae_v2.json", 22},
};

auto const normalized = NormalizeHuggingFaceRepositorySnapshot(std::move(snapshot));
Assert::AreEqual(L"francislabounty/stereo2spatial-v1", normalized.repoId.c_str());
Assert::AreEqual(L"fe6683ab883474fabd38e83cbbdd6f72fbf5c903", normalized.revision.c_str());
Assert::AreEqual(normalized.revision.c_str(), normalized.resolvedRevision.c_str());
Assert::AreEqual(static_cast<size_t>(3), normalized.files.size());
Assert::AreEqual(L"config.json", normalized.files[0].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(11), normalized.files[0].sizeBytes);
Assert::AreEqual(L"vae/ear_vae_v2.json", normalized.files[1].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(22), normalized.files[1].sizeBytes);
Assert::AreEqual(L"vae/ear_vae_v2_48k.pyt", normalized.files[2].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(33), normalized.files[2].sizeBytes);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(NormalizeHuggingFaceRepositorySnapshotRejectsDuplicateAndCollidingFilePaths)
{
    HuggingFaceRepositorySnapshot duplicateSnapshot;
    duplicateSnapshot.repositoryType = HuggingFaceRepositoryType::Model;
    duplicateSnapshot.repoId = L"francislabounty/stereo2spatial-v1";
    duplicateSnapshot.revision = L"fe6683ab883474fabd38e83cbbdd6f72fbf5c903";
    duplicateSnapshot.files = {
        {L"config.json", 11},
        {L".\\config.json", 11},
    };

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const normalized =
                    NormalizeHuggingFaceRepositorySnapshot(duplicateSnapshot);
                (void)normalized; });

    HuggingFaceRepositorySnapshot collidingSnapshot;
    collidingSnapshot.repositoryType = HuggingFaceRepositoryType::Model;
    collidingSnapshot.repoId = L"francislabounty/stereo2spatial-v1";
    collidingSnapshot.revision = L"fe6683ab883474fabd38e83cbbdd6f72fbf5c903";
    collidingSnapshot.files = {
        {L"config.json", 11},
        {L"Config.json", 11},
    };

    Assert::ExpectException<std::runtime_error>([&]()
                                                {
                auto const normalized =
                    NormalizeHuggingFaceRepositorySnapshot(collidingSnapshot);
                (void)normalized; });
}
}
;
}
