#include "Shell/Composition/ShellViewportUtilities.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

#include <CppUnitTest.h>

#include <cstdint>
#include <vector>

#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
[[nodiscard]] winrt::Windows::Foundation::IInspectable MakeViewportIdentity(int32_t const value)
{
    return winrt::Windows::Foundation::PropertyValue::CreateInt32(value);
}

struct ViewportInteractionHarness
{
    ::Stereo2Spatial::ShellListViewportInteractionState state;
    int registerCount = 0;
    int unregisterCount = 0;
    int maybeLoadMoreCount = 0;
    int themeProbeCount = 0;
    std::vector<std::wstring> unregisterViewportKinds;
    std::function<void()> registeredViewChangedHandler;

    [[nodiscard]] ::Stereo2Spatial::ShellListViewportInteractionContext BuildContext(
        bool const queueThemeProbeOnContentLoaded)
    {
        return ::Stereo2Spatial::ShellListViewportInteractionContext{
            .queueThemeProbeOnContentLoaded = queueThemeProbeOnContentLoaded,
            .registerViewChanged =
                [this](
                    winrt::Windows::Foundation::IInspectable const& viewport,
                    std::function<void()> const& onViewChanged)
            {
                ++registerCount;
                registeredViewChangedHandler = onViewChanged;
                if (viewport)
                {
                    unregisterViewportKinds.emplace_back(L"registered");
                }
                return winrt::event_token{7};
            },
            .unregisterViewChanged =
                [this](
                    winrt::Windows::Foundation::IInspectable const& viewport,
                    winrt::event_token const&)
            {
                ++unregisterCount;
                unregisterViewportKinds.emplace_back(viewport ? L"non_null" : L"null");
            },
            .maybeLoadMore =
                [this]()
            {
                ++maybeLoadMoreCount;
            },
            .queueThemeVisualProbe =
                [this]()
            {
                ++themeProbeCount;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellViewportInteractionHandlersTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ViewportLoadedInteractionRegistersAndSchedulesFollowups)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ViewportLoadedInteractionReusesExistingRegistrationForSameViewport)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ViewportUnloadedInteractionClearsRegistrationState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ThemeProbeContentLoadedInteractionHonorsFeatureFlag)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(IncrementalLoadThresholdUsesRemainingScrollableDistance)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(ViewportLoadedInteractionRegistersAndSchedulesFollowups){
                                                                        ViewportInteractionHarness harness;
auto const viewport = MakeViewportIdentity(1);

::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
    harness.state,
    harness.BuildContext(true),
    viewport);

Assert::AreEqual(1, harness.registerCount);
Assert::AreEqual(0, harness.unregisterCount);
Assert::AreEqual(1, harness.maybeLoadMoreCount);
Assert::AreEqual(1, harness.themeProbeCount);
Assert::IsTrue(harness.state.viewChangedRegistered);
Assert::IsTrue(harness.state.viewport == viewport);
Assert::AreEqual(int64_t{7}, harness.state.viewChangedToken.value);

Assert::IsTrue(static_cast<bool>(harness.registeredViewChangedHandler));
harness.registeredViewChangedHandler();
Assert::AreEqual(2, harness.maybeLoadMoreCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ViewportLoadedInteractionReusesExistingRegistrationForSameViewport)
{
    ViewportInteractionHarness harness;
    auto const viewport = MakeViewportIdentity(2);
    harness.state.viewport = viewport;
    harness.state.viewChangedRegistered = true;
    harness.state.viewChangedToken = winrt::event_token{9};

    ::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
        harness.state,
        harness.BuildContext(false),
        viewport);

    Assert::AreEqual(0, harness.registerCount);
    Assert::AreEqual(0, harness.unregisterCount);
    Assert::AreEqual(1, harness.maybeLoadMoreCount);
    Assert::AreEqual(0, harness.themeProbeCount);
    Assert::IsTrue(harness.state.viewChangedRegistered);
    Assert::IsTrue(harness.state.viewport == viewport);
    Assert::AreEqual(int64_t{9}, harness.state.viewChangedToken.value);
}

TEST_METHOD(ViewportUnloadedInteractionClearsRegistrationState)
{
    ViewportInteractionHarness harness;
    auto const firstViewport = MakeViewportIdentity(1);
    auto const secondViewport = MakeViewportIdentity(2);
    harness.state.viewport = firstViewport;
    harness.state.viewChangedRegistered = true;
    harness.state.viewChangedToken = winrt::event_token{5};

    ::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
        harness.state,
        harness.BuildContext(false),
        secondViewport);

    Assert::AreEqual(1, harness.unregisterCount);
    Assert::AreEqual(1, harness.registerCount);
    Assert::IsTrue(harness.state.viewport == secondViewport);
    Assert::IsTrue(harness.state.viewChangedRegistered);

    ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
        harness.state,
        harness.BuildContext(false));

    Assert::AreEqual(2, harness.unregisterCount);
    Assert::IsFalse(harness.state.viewChangedRegistered);
    Assert::IsFalse(static_cast<bool>(harness.state.viewport));
    Assert::AreEqual(int64_t{0}, harness.state.viewChangedToken.value);
}

TEST_METHOD(ThemeProbeContentLoadedInteractionHonorsFeatureFlag)
{
    int themeProbeCount = 0;

    ::Stereo2Spatial::ExecuteThemeProbeContentLoadedInteraction(
        nullptr,
        false,
        [&themeProbeCount]()
        {
            ++themeProbeCount;
        });
    Assert::AreEqual(0, themeProbeCount);

    ::Stereo2Spatial::ExecuteThemeProbeContentLoadedInteraction(
        nullptr,
        true,
        [&themeProbeCount]()
        {
            ++themeProbeCount;
        });
    Assert::AreEqual(1, themeProbeCount);
}

TEST_METHOD(IncrementalLoadThresholdUsesRemainingScrollableDistance)
{
    Assert::IsTrue(::Stereo2Spatial::IsNearIncrementalLoadThreshold(1000.0, 700.0));
    Assert::IsFalse(::Stereo2Spatial::IsNearIncrementalLoadThreshold(1000.0, 600.0));
}
}
;
}
