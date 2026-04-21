#include "Shell/Settings/SettingsStore.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSettingsStoreTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(NormalizeNamespacePrefixTrimsSeparators)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(StorageKeyUsesNormalizedNamespacePrefix)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(NormalizeNamespacePrefixTrimsSeparators){
                                    Assert::AreEqual(
                                        L"shell.test.",
                                        ::Stereo2Spatial::ShellSettingsStore::NormalizeNamespacePrefix(L"shell.test:: ").c_str());
Assert::AreEqual(
    L"",
    ::Stereo2Spatial::ShellSettingsStore::NormalizeNamespacePrefix(L" ::: ").c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(StorageKeyUsesNormalizedNamespacePrefix)
{
    ::Stereo2Spatial::ShellSettingsStore store{L"shell.settings:: "};

    Assert::IsTrue(store.HasNamespacePrefix());
    Assert::AreEqual(L"shell.settings.restore_last_session", store.StorageKey(L"restore_last_session").c_str());

    ::Stereo2Spatial::ShellSettingsStore defaultStore;
    Assert::IsFalse(defaultStore.HasNamespacePrefix());
    Assert::AreEqual(L"restore_last_session", defaultStore.StorageKey(L"restore_last_session").c_str());
}
}
;
}
