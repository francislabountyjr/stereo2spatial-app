#include "TestSupport.h"

#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"
#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <CppUnitTest.h>
#include <nlohmann/json.hpp>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial
{
std::vector<HuggingFaceRepositorySnapshotFile> ParseHuggingFaceRepositoryTreeEntries(
    nlohmann::json const& payload);
}

namespace Stereo2Spatial::Tests
{
TEST_CLASS(HuggingFaceHubClientTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ParseHuggingFaceRepositoryTreeEntriesUsesTreeFileMetadata)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ParseHuggingFaceRepositoryTreeEntriesRejectsMissingFileSizeMetadata)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ResolveHuggingFaceResolvedRevisionPrefersImmutableRequestedRevision)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(PrepareHuggingFacePartialDownloadPlanCreatesMissingParentDirectories)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(PrepareHuggingFacePartialDownloadPlanResumesFromSmallerPartFile)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(PrepareHuggingFacePartialDownloadPlanResetsInvalidPartTargets)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildHuggingFaceUserAgentIncludesVersionAndChannel)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ParseHuggingFaceRepositoryTreeEntriesUsesTreeFileMetadata){
                                                                                                auto const payload = nlohmann::json::parse(R"json(
[
  {
    "type": "directory",
    "size": 0,
    "path": "vae"
  },
  {
    "type": "file",
    "size": 1578,
    "path": ".gitattributes"
  },
  {
    "type": "file",
    "size": 3236,
    "path": "README.md"
  },
  {
    "type": "file",
    "size": 592,
    "path": "config.json"
  },
  {
    "type": "file",
    "size": 1451011544,
    "path": "model.safetensors"
  },
  {
    "type": "file",
    "size": 666,
    "path": "vae/ear_vae_v2.json"
  },
  {
    "type": "file",
    "size": 673753246,
    "path": "vae/ear_vae_v2_48k.pyt"
  }
]
)json");

auto const files = ParseHuggingFaceRepositoryTreeEntries(payload);

Assert::AreEqual(static_cast<size_t>(6), files.size());
Assert::AreEqual(L".gitattributes", files[0].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(1578), files[0].sizeBytes);
Assert::AreEqual(L"README.md", files[1].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(3236), files[1].sizeBytes);
Assert::AreEqual(L"config.json", files[2].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(592), files[2].sizeBytes);
Assert::AreEqual(L"model.safetensors", files[3].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(1451011544), files[3].sizeBytes);
Assert::AreEqual(L"vae/ear_vae_v2.json", files[4].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(666), files[4].sizeBytes);
Assert::AreEqual(L"vae/ear_vae_v2_48k.pyt", files[5].relativePath.c_str());
Assert::AreEqual(static_cast<uint64_t>(673753246), files[5].sizeBytes);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ParseHuggingFaceRepositoryTreeEntriesRejectsMissingFileSizeMetadata)
{
    auto const payload = nlohmann::json::parse(R"json(
[
  {
    "type": "file",
    "path": ".gitattributes"
  }
]
)json");

    Assert::ExpectException<std::runtime_error>([&payload]()
                                                { (void)ParseHuggingFaceRepositoryTreeEntries(payload); });
}

TEST_METHOD(ResolveHuggingFaceResolvedRevisionPrefersImmutableRequestedRevision)
{
    auto const pinnedRevision =
        ::Stereo2Spatial::ResolveHuggingFaceResolvedRevision(
            L"FE6683AB883474FABD38E83CBBDD6F72FBF5C903",
            L"f98525c7e728d72a7e7c77e894023993d9859b95");
    Assert::AreEqual(
        L"fe6683ab883474fabd38e83cbbdd6f72fbf5c903",
        pinnedRevision.c_str());

    auto const branchResolvedRevision =
        ::Stereo2Spatial::ResolveHuggingFaceResolvedRevision(
            L"main",
            L"F98525C7E728D72A7E7C77E894023993D9859B95");
    Assert::AreEqual(
        L"f98525c7e728d72a7e7c77e894023993d9859b95",
        branchResolvedRevision.c_str());
}

TEST_METHOD(PrepareHuggingFacePartialDownloadPlanCreatesMissingParentDirectories)
{
    TemporaryDirectory temp(L"huggingface_partial_parent_create");
    auto const destinationPath = temp.Path() / L"bundle" / L"vae" / L"ear_vae_v2.json";

    auto const plan = ::Stereo2Spatial::Detail::PrepareHuggingFacePartialDownloadPlan(
        destinationPath,
        64);

    auto expectedTemporaryPath = destinationPath;
    expectedTemporaryPath += L".part";
    Assert::AreEqual(expectedTemporaryPath.native(), plan.temporaryPath.native());
    Assert::AreEqual(static_cast<uint64_t>(0), plan.resumeOffset);
    Assert::IsTrue(std::filesystem::exists(destinationPath.parent_path()));
}

TEST_METHOD(PrepareHuggingFacePartialDownloadPlanResumesFromSmallerPartFile)
{
    TemporaryDirectory temp(L"huggingface_partial_resume");
    auto const destinationPath = temp.Path() / L"model.safetensors";
    auto partPath = destinationPath;
    partPath += L".part";
    EnsureFile(partPath, "resume-me");

    auto const plan = ::Stereo2Spatial::Detail::PrepareHuggingFacePartialDownloadPlan(
        destinationPath,
        64);

    Assert::AreEqual(partPath.native(), plan.temporaryPath.native());
    Assert::AreEqual(static_cast<uint64_t>(9), plan.resumeOffset);
    Assert::IsTrue(std::filesystem::exists(partPath));
}

TEST_METHOD(PrepareHuggingFacePartialDownloadPlanResetsInvalidPartTargets)
{
    TemporaryDirectory temp(L"huggingface_partial_reset");
    auto const completedPath = temp.Path() / L"config.json";
    auto completedPartPath = completedPath;
    completedPartPath += L".part";
    EnsureFile(completedPartPath, "complete");

    auto const completedPlan = ::Stereo2Spatial::Detail::PrepareHuggingFacePartialDownloadPlan(
        completedPath,
        8);

    Assert::AreEqual(static_cast<uint64_t>(0), completedPlan.resumeOffset);
    Assert::IsFalse(std::filesystem::exists(completedPartPath));

    auto const directoryPath = temp.Path() / L"README.md";
    auto directoryPartPath = directoryPath;
    directoryPartPath += L".part";
    std::filesystem::create_directories(directoryPartPath / L"nested");

    auto const directoryPlan = ::Stereo2Spatial::Detail::PrepareHuggingFacePartialDownloadPlan(
        directoryPath,
        64);

    Assert::AreEqual(static_cast<uint64_t>(0), directoryPlan.resumeOffset);
    Assert::IsFalse(std::filesystem::exists(directoryPartPath));
}

TEST_METHOD(BuildHuggingFaceUserAgentIncludesVersionAndChannel)
{
    auto const userAgent = ::Stereo2Spatial::Detail::BuildHuggingFaceUserAgent(
        L" 1.2.3.4 ",
        L" Automation ");

    Assert::AreEqual(
        L"Stereo2Spatial/1.2.3.4 Stereo2SpatialChannel/automation",
        userAgent.c_str());
}
}
;
}
