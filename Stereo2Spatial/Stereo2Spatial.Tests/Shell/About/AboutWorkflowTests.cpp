#include "Shell/About/AboutWorkflow.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
void AssertAboutLink(
    std::wstring_view const tag,
    std::wstring_view const expectedLabel,
    std::wstring_view const expectedUri)
{
    auto const definition = ::Stereo2Spatial::ResolveShellAboutLinkDefinition(tag);
    Assert::IsTrue(definition.has_value(), L"Expected the About workflow to resolve the requested link tag.");
    Assert::AreEqual(std::wstring{expectedLabel}.c_str(), std::wstring{definition->label}.c_str());
    Assert::AreEqual(std::wstring{expectedUri}.c_str(), std::wstring{definition->uri}.c_str());
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(AboutWorkflowTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(AboutWorkflowPublishesStableLinkDefinitions)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(AboutWorkflowRejectsUnknownLinkTags)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(AboutWorkflowFormatsPackageVersionSummary)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(AboutWorkflowRestrictsStoreUpdateChecksToStoreLikePackageIdentities)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(AboutWorkflowBuildsStoreProductLaunchUri)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(AboutWorkflowPublishesStableLinkDefinitions){
                                                                        auto const& definitions = ::Stereo2Spatial::ShellAboutLinkDefinitions();
Assert::AreEqual(static_cast<size_t>(7), definitions.size());

AssertAboutLink(
    L"creator",
    L"Francis LaBounty",
    L"https://francislabounty.com");
AssertAboutLink(
    L"github_profile",
    L"GitHub",
    L"https://github.com/francislabountyjr/");
AssertAboutLink(
    L"model_repo",
    L"Model Repo",
    L"https://github.com/francislabountyjr/stereo2spatial");
AssertAboutLink(
    L"app_repo",
    L"App Repo",
    L"https://github.com/francislabountyjr/stereo2spatial-app");
AssertAboutLink(
    L"huggingface_v2",
    L"V2 Model on Hugging Face",
    L"https://huggingface.co/francislabounty/stereo2spatial-v2-binaural");
AssertAboutLink(
    L"app_docs",
    L"App Docs",
    L"https://stereo2spatial.francislabounty.com/docs");
AssertAboutLink(
    L"case_study",
    L"Case Study",
    L"https://francislabounty.com/blog/stereo2spatial");
} // namespace Stereo2Spatial::Tests

TEST_METHOD(AboutWorkflowRejectsUnknownLinkTags)
{
    auto const definition = ::Stereo2Spatial::ResolveShellAboutLinkDefinition(L"missing_link");
    Assert::IsFalse(definition.has_value());
}

TEST_METHOD(AboutWorkflowFormatsPackageVersionSummary)
{
    auto const summary = ::Stereo2Spatial::BuildShellAboutVersionSummary(1, 2, 3, 4);
    Assert::AreEqual(L"Version 1.2.3.4", summary.c_str());
}

TEST_METHOD(AboutWorkflowRestrictsStoreUpdateChecksToStoreLikePackageIdentities)
{
    Assert::IsFalse(
        ::Stereo2Spatial::ShellAboutPackageSupportsStoreUpdateChecks(
            ::Stereo2Spatial::kShellAboutDevPackageIdentityName));
    Assert::IsFalse(
        ::Stereo2Spatial::ShellAboutPackageSupportsStoreUpdateChecks(
            ::Stereo2Spatial::kShellAboutAutomationPackageIdentityName));
    Assert::IsTrue(
        ::Stereo2Spatial::ShellAboutPackageSupportsStoreUpdateChecks(
            ::Stereo2Spatial::kShellAboutStorePackageIdentityName));
    Assert::IsFalse(::Stereo2Spatial::ShellAboutPackageSupportsStoreUpdateChecks(L""));
}

TEST_METHOD(AboutWorkflowBuildsStoreProductLaunchUri)
{
    auto const uri = ::Stereo2Spatial::BuildShellAboutStoreProductLaunchUri(L"9ABCDEFG123");
    Assert::AreEqual(L"ms-windows-store://pdp/?ProductId=9ABCDEFG123", uri.ToString().c_str());
}
}
;
}
