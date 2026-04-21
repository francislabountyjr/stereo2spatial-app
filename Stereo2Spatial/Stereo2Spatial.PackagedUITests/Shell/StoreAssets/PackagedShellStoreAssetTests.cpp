#include "../../Infrastructure/PackagedUiAutomation.h"

#include <gdiplus.h>

#include <algorithm>
#include <cwctype>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial::Tests
{
namespace
{
constexpr wchar_t kStoreScreenshotOutputDirEnv[] =
    L"STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR";
constexpr wchar_t kStoreScreenshotWidthEnv[] =
    L"STEREO2SPATIAL_STORE_SCREENSHOTS_WIDTH";
constexpr wchar_t kStoreScreenshotHeightEnv[] =
    L"STEREO2SPATIAL_STORE_SCREENSHOTS_HEIGHT";
constexpr wchar_t kStoreScreenshotSectionsEnv[] =
    L"STEREO2SPATIAL_STORE_SCREENSHOTS_SECTIONS";

constexpr int kDefaultScreenshotWidth = 3840;
constexpr int kDefaultScreenshotHeight = 2160;
constexpr auto kCaptureSettleDelay = std::chrono::milliseconds(900);
constexpr UINT kPrintWindowRenderFullContent = 0x00000002;

enum class ScreenshotSection
{
    Library,
    Queue,
    History,
    Settings,
    About,
};

struct ScreenshotSeedData
{
    fs::path stateRoot;
    fs::path libraryRoot;
    std::wstring modelTitle;
    std::wstring queueTrackTitle;
    std::wstring libraryTrackTitleB;
    std::wstring historySessionTitle;
    std::wstring historyInputTitle;
};

class ScopedGdiPlusSession
{
  public:
    ScopedGdiPlusSession()
    {
        Gdiplus::GdiplusStartupInput startupInput;
        auto const status = Gdiplus::GdiplusStartup(
            &m_token,
            &startupInput,
            nullptr);
        if (status != Gdiplus::Ok)
        {
            throw std::runtime_error("Failed to initialize GDI+ for screenshot capture.");
        }
    }

    ~ScopedGdiPlusSession()
    {
        if (m_token != 0)
        {
            Gdiplus::GdiplusShutdown(m_token);
        }
    }

    ScopedGdiPlusSession(ScopedGdiPlusSession const&) = delete;
    ScopedGdiPlusSession& operator=(ScopedGdiPlusSession const&) = delete;

  private:
    ULONG_PTR m_token = 0;
};

[[nodiscard]] std::wstring TrimWhitespace(std::wstring value)
{
    auto const isWhitespace = [](wchar_t ch)
    {
        return std::iswspace(static_cast<unsigned short>(ch)) != 0;
    };

    while (!value.empty() && isWhitespace(value.front()))
    {
        value.erase(value.begin());
    }

    while (!value.empty() && isWhitespace(value.back()))
    {
        value.pop_back();
    }

    return value;
}

[[nodiscard]] std::wstring ToLowerAscii(std::wstring value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](wchar_t ch)
        {
            return static_cast<wchar_t>(std::towlower(static_cast<unsigned short>(ch)));
        });
    return value;
}

[[nodiscard]] int ReadPositiveIntEnvironmentVariable(
    std::wstring_view name,
    int fallbackValue)
{
    auto const rawValue = TrimWhitespace(ReadTestEnvironmentVariable(name));
    if (rawValue.empty())
    {
        return fallbackValue;
    }

    try
    {
        auto const parsed = std::stoi(rawValue);
        return parsed > 0 ? parsed : fallbackValue;
    }
    catch (...)
    {
        return fallbackValue;
    }
}

[[nodiscard]] fs::path ResolveScreenshotOutputDirectory()
{
    auto const rawValue = TrimWhitespace(
        ReadTestEnvironmentVariable(kStoreScreenshotOutputDirEnv));
    if (rawValue.empty())
    {
        return {};
    }

    auto const outputPath = fs::path(rawValue);
    std::error_code error;
    fs::create_directories(outputPath, error);
    if (error)
    {
        throw std::runtime_error("Failed to create the screenshot output directory.");
    }

    return outputPath;
}

[[nodiscard]] std::vector<ScreenshotSection> ResolveRequestedSections()
{
    auto const rawValue = TrimWhitespace(
        ReadTestEnvironmentVariable(kStoreScreenshotSectionsEnv));
    if (rawValue.empty())
    {
        return {
            ScreenshotSection::Library,
            ScreenshotSection::Queue,
            ScreenshotSection::History,
            ScreenshotSection::Settings,
        };
    }

    std::vector<ScreenshotSection> sections;
    size_t startIndex = 0;
    while (startIndex <= rawValue.size())
    {
        auto delimiterIndex = rawValue.find_first_of(L",;", startIndex);
        if (delimiterIndex == std::wstring::npos)
        {
            delimiterIndex = rawValue.size();
        }

        auto token = ToLowerAscii(TrimWhitespace(
            rawValue.substr(startIndex, delimiterIndex - startIndex)));
        if (!token.empty())
        {
            if (token == L"library")
            {
                sections.push_back(ScreenshotSection::Library);
            }
            else if (token == L"queue")
            {
                sections.push_back(ScreenshotSection::Queue);
            }
            else if (token == L"history" || token == L"activity")
            {
                sections.push_back(ScreenshotSection::History);
            }
            else if (token == L"settings")
            {
                sections.push_back(ScreenshotSection::Settings);
            }
            else if (token == L"about")
            {
                sections.push_back(ScreenshotSection::About);
            }
            else
            {
                auto const message =
                    std::wstring(L"Unsupported screenshot section token: ") + token;
                Assert::Fail(message.c_str());
            }
        }

        if (delimiterIndex == rawValue.size())
        {
            break;
        }

        startIndex = delimiterIndex + 1;
    }

    Assert::IsFalse(
        sections.empty(),
        L"At least one screenshot section must be requested.");
    return sections;
}

void EnablePerMonitorDpiAwarenessForCapture()
{
    static bool initialized = false;
    if (initialized)
    {
        return;
    }

    initialized = true;
    if (::SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
    {
        return;
    }

    (void)::SetProcessDPIAware();
}

[[nodiscard]] CLSID ResolvePngEncoderClsid()
{
    UINT encoderCount = 0;
    UINT encoderBytes = 0;
    auto const status = Gdiplus::GetImageEncodersSize(
        &encoderCount,
        &encoderBytes);
    if (status != Gdiplus::Ok || encoderCount == 0 || encoderBytes == 0)
    {
        throw std::runtime_error("Failed to enumerate image encoders for screenshot capture.");
    }

    auto encoders = std::make_unique<Gdiplus::ImageCodecInfo[]>(
        encoderBytes / sizeof(Gdiplus::ImageCodecInfo));
    if (Gdiplus::GetImageEncoders(
            encoderCount,
            encoderBytes,
            encoders.get()) != Gdiplus::Ok)
    {
        throw std::runtime_error("Failed to load image encoders for screenshot capture.");
    }

    for (UINT index = 0; index < encoderCount; ++index)
    {
        if (encoders[index].MimeType != nullptr &&
            std::wcscmp(encoders[index].MimeType, L"image/png") == 0)
        {
            return encoders[index].Clsid;
        }
    }

    throw std::runtime_error("PNG image encoder was not available for screenshot capture.");
}

void SaveBitmapAsPng(HBITMAP bitmapHandle, fs::path const& outputPath)
{
    auto bitmap = std::unique_ptr<Gdiplus::Bitmap>(
        Gdiplus::Bitmap::FromHBITMAP(bitmapHandle, nullptr));
    if (!bitmap || bitmap->GetLastStatus() != Gdiplus::Ok)
    {
        throw std::runtime_error("Failed to convert the captured window bitmap.");
    }

    auto const pngEncoderClsid = ResolvePngEncoderClsid();
    if (bitmap->Save(outputPath.c_str(), &pngEncoderClsid, nullptr) != Gdiplus::Ok)
    {
        throw std::runtime_error("Failed to save the captured window bitmap as PNG.");
    }
}

void ResizeWindowForCapture(HWND windowHandle, int width, int height)
{
    Assert::IsTrue(windowHandle != nullptr, L"Window handle was null.");
    Assert::IsTrue(width > 0, L"Screenshot width must be positive.");
    Assert::IsTrue(height > 0, L"Screenshot height must be positive.");

    ::ShowWindow(windowHandle, SW_RESTORE);
    Assert::IsTrue(
        ::SetWindowPos(
            windowHandle,
            HWND_TOP,
            0,
            0,
            width,
            height,
            SWP_NOOWNERZORDER | SWP_SHOWWINDOW) != FALSE,
        L"Failed to resize the Stereo2Spatial window for screenshot capture.");

    ::BringWindowToTop(windowHandle);
    ::SetForegroundWindow(windowHandle);
    ::RedrawWindow(
        windowHandle,
        nullptr,
        nullptr,
        RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    WaitForAutomationRetrySlice(kCaptureSettleDelay);

    RECT windowRect{};
    winrt::check_bool(::GetWindowRect(windowHandle, &windowRect));
    auto const actualWidth = static_cast<int>(windowRect.right - windowRect.left);
    auto const actualHeight = static_cast<int>(windowRect.bottom - windowRect.top);

    Assert::AreEqual<int>(
        width,
        actualWidth,
        L"Stereo2Spatial window width did not settle to the requested capture width.");
    Assert::AreEqual<int>(
        height,
        actualHeight,
        L"Stereo2Spatial window height did not settle to the requested capture height.");
}

void CaptureWindowToPng(HWND windowHandle, fs::path const& outputPath)
{
    RECT windowRect{};
    winrt::check_bool(::GetWindowRect(windowHandle, &windowRect));
    auto const width = windowRect.right - windowRect.left;
    auto const height = windowRect.bottom - windowRect.top;

    Assert::IsTrue(width > 0, L"Screenshot capture window width must be positive.");
    Assert::IsTrue(height > 0, L"Screenshot capture window height must be positive.");

    std::error_code error;
    fs::create_directories(outputPath.parent_path(), error);
    if (error)
    {
        throw std::runtime_error("Failed to create the screenshot output directory tree.");
    }

    auto screenDc = wil::unique_hdc(::GetDC(nullptr));
    Assert::IsNotNull(screenDc.get(), L"Failed to acquire the screen device context.");

    auto memoryDc = wil::unique_hdc(::CreateCompatibleDC(screenDc.get()));
    Assert::IsNotNull(memoryDc.get(), L"Failed to create a memory device context.");

    auto bitmapHandle = wil::unique_hbitmap(::CreateCompatibleBitmap(
        screenDc.get(),
        width,
        height));
    Assert::IsNotNull(bitmapHandle.get(), L"Failed to create a compatible bitmap for capture.");

    auto previousBitmap = ::SelectObject(memoryDc.get(), bitmapHandle.get());
    Assert::IsNotNull(previousBitmap, L"Failed to select the capture bitmap.");
    auto const restoreBitmap = wil::scope_exit([&]() noexcept
                                               { ::SelectObject(memoryDc.get(), previousBitmap); });

    auto const rendered = ::PrintWindow(
        windowHandle,
        memoryDc.get(),
        kPrintWindowRenderFullContent);
    if (rendered == FALSE)
    {
        Assert::IsTrue(
            ::BitBlt(
                memoryDc.get(),
                0,
                0,
                width,
                height,
                screenDc.get(),
                windowRect.left,
                windowRect.top,
                SRCCOPY | CAPTUREBLT) != FALSE,
            L"Failed to capture the Stereo2Spatial window.");
    }

    SaveBitmapAsPng(bitmapHandle.get(), outputPath);
}

[[nodiscard]] std::wstring ScreenshotFileNameForSection(
    ScreenshotSection section)
{
    switch (section)
    {
    case ScreenshotSection::Library:
        return L"01-library.png";
    case ScreenshotSection::Queue:
        return L"02-queue.png";
    case ScreenshotSection::History:
        return L"03-history.png";
    case ScreenshotSection::Settings:
        return L"04-settings.png";
    case ScreenshotSection::About:
        return L"05-about.png";
    }

    return L"99-unknown.png";
}

ScreenshotSeedData SeedScreenshotState(TemporaryDirectory const& temp)
{
    ScreenshotSeedData data{};
    data.stateRoot = temp.Path() / L"state";
    data.libraryRoot = temp.Path() / L"library";
    data.modelTitle = L"Stereo2Spatial v1";
    data.queueTrackTitle = L"Night Drive";
    data.libraryTrackTitleB = L"Velvet Horizon";
    data.historySessionTitle = L"City Lights Session";
    data.historyInputTitle = L"City Lights";

    EnsureLibraryStateDatabase(data.stateRoot.native());
    EnsureShellStateDatabase(data.stateRoot.native());
    EnsureReadyModelBundle(data.stateRoot / L"models" / data.modelTitle);

    auto const queueTrackPath = data.libraryRoot / (data.queueTrackTitle + L".wav");
    auto const libraryTrackPathB = data.libraryRoot / (data.libraryTrackTitleB + L".wav");
    EnsureStereoPcm16WaveFile(queueTrackPath);
    EnsureStereoPcm16WaveFile(libraryTrackPathB);
    AddLibraryRoot(data.stateRoot.native(), data.libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(data.stateRoot.native());
    Assert::AreEqual(
        static_cast<size_t>(2),
        seededTracks.size(),
        L"Expected exactly two seeded library tracks for store screenshots.");

    int64_t queuedTrackId = 0;
    for (auto const& track : seededTracks)
    {
        if (track.title == data.queueTrackTitle)
        {
            queuedTrackId = track.trackId;
            break;
        }
    }

    Assert::AreNotEqual(
        static_cast<int64_t>(0),
        queuedTrackId,
        L"Failed to resolve the seeded queue track for screenshot capture.");

    EnqueueLibraryTrackGeneration(
        data.stateRoot.native(),
        queuedTrackId,
        data.modelTitle,
        (data.stateRoot / L"models" / data.modelTitle).native(),
        L"Included HRTF",
        L"included://default",
        L"heun",
        64,
        0,
        false,
        true,
        false);

    auto const historyInputPath = data.libraryRoot / (data.historyInputTitle + L".wav");
    EnsureStereoPcm16WaveFile(historyInputPath);

    auto const historyOutputRoot = temp.Path() / L"outputs" / L"city_lights_session";
    auto const historySpatialArtifact = historyOutputRoot / L"spatial_714.wav";
    auto const historyBinauralArtifact = historyOutputRoot / L"binaural.wav";
    EnsureStereoPcm16WaveFile(historySpatialArtifact);
    EnsureStereoPcm16WaveFile(historyBinauralArtifact);

    ::Stereo2Spatial::PreparedGenerationJob completedHistoryJob;
    completedHistoryJob.sessionName = data.historySessionTitle;
    completedHistoryJob.inputTitle = data.historyInputTitle;
    completedHistoryJob.inputPath = historyInputPath.native();
    completedHistoryJob.modelTitle = data.modelTitle;
    completedHistoryJob.modelPath = (data.stateRoot / L"models" / data.modelTitle).native();
    completedHistoryJob.hrtfTitle = L"Included HRTF";
    completedHistoryJob.hrtfPath = L"included://default";
    completedHistoryJob.outputRoot = historyOutputRoot.native();
    completedHistoryJob.inferenceSolver = L"unipc";
    completedHistoryJob.inferenceSolverSteps = 27;
    completedHistoryJob.generationSeed = 4242;

    auto const completedHistoryJobId = InsertPreparedGenerationJob(
        data.stateRoot.native(),
        completedHistoryJob);
    MarkGenerationJobRunning(
        data.stateRoot.native(),
        completedHistoryJobId,
        L"Preparing seeded completed history item for store screenshots.");

    ::Stereo2Spatial::GenerationJobExecutionUpdate historyUpdate;
    historyUpdate.statusDetail = L"Completed local spatial render.";
    historyUpdate.spatialArtifactPath = historySpatialArtifact.native();
    historyUpdate.binauralArtifactPath = historyBinauralArtifact.native();
    historyUpdate.inputSampleRate = 48000;
    historyUpdate.inputChannelCount = 2;
    historyUpdate.inputFrameCount = 48000 * 60;
    historyUpdate.inputDurationSeconds = 60.0;
    historyUpdate.outputSampleRate = 48000;
    historyUpdate.outputChannelCount = 10;
    historyUpdate.outputFrameCount = 48000 * 60;
    historyUpdate.outputDurationSeconds = 60.0;
    CompleteGenerationJobCompleted(
        data.stateRoot.native(),
        completedHistoryJobId,
        historyUpdate);

    return data;
}

void NavigateToLibrary(
    IUIAutomation* automation,
    IUIAutomationElement* rootElement,
    ScreenshotSeedData const& seedData)
{
    auto const libraryNavItem = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
    ActivateElement(libraryNavItem.get());

    auto const libraryList = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"LibraryTrackListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryList.get(), L"Library list did not appear.");

    Assert::IsNotNull(
        WaitForDescendantByName(
            automation,
            libraryList.get(),
            seedData.queueTrackTitle,
            std::chrono::seconds(10))
            .get(),
        L"First seeded library track did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation,
            libraryList.get(),
            seedData.libraryTrackTitleB,
            std::chrono::seconds(10))
            .get(),
        L"Second seeded library track did not appear.");
}

void NavigateToQueue(
    IUIAutomation* automation,
    IUIAutomationElement* rootElement,
    ScreenshotSeedData const& seedData)
{
    auto const queueNavItem = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"QueueNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(queueNavItem.get(), L"Queue navigation item was not found.");
    ActivateElement(queueNavItem.get());

    auto const queueList = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"LibraryQueueListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(queueList.get(), L"Queue list did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation,
            queueList.get(),
            seedData.queueTrackTitle,
            std::chrono::seconds(10))
            .get(),
        L"Seeded queue item did not appear.");
}

void NavigateToHistory(
    IUIAutomation* automation,
    IUIAutomationElement* rootElement,
    ScreenshotSeedData const& seedData)
{
    auto const historyNavItem = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"HistoryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(historyNavItem.get(), L"History navigation item was not found.");
    ActivateElement(historyNavItem.get());

    auto const historyList = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"HistoryListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(historyList.get(), L"History list did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation,
            historyList.get(),
            seedData.historySessionTitle,
            std::chrono::seconds(10))
            .get(),
        L"Seeded history item did not appear.");
}

void NavigateToSettings(
    IUIAutomation* automation,
    IUIAutomationElement* rootElement,
    IUIAutomationElement* desktopRoot,
    ScreenshotSeedData const& seedData)
{
    auto const settingsNavItem = WaitForSettingsNavigationItem(
        automation,
        rootElement);
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
    ActivateElement(settingsNavItem.get());

    auto const modelComboBox = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"SettingsModelComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(modelComboBox.get(), L"Settings model combo box did not appear.");
    ExpandElement(modelComboBox.get());

    auto const modelItem = WaitForDescendantByNameAndControlType(
        automation,
        desktopRoot,
        seedData.modelTitle,
        UIA_ListItemControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(modelItem.get(), L"Seeded model did not appear in Settings.");
    ActivateElement(modelItem.get());

    Assert::IsNotNull(
        WaitForEnabledDescendantByAutomationId(
            automation,
            rootElement,
            L"SettingsModelResidencyButton",
            std::chrono::seconds(10))
            .get(),
        L"Settings model residency button did not become enabled.");
    Assert::IsNotNull(
        WaitForDescendantByAutomationId(
            automation,
            rootElement,
            L"GenerationSamplerComboBox",
            std::chrono::seconds(10))
            .get(),
        L"Generation sampler combo box did not appear.");
}

void NavigateToAbout(
    IUIAutomation* automation,
    IUIAutomationElement* rootElement)
{
    auto const aboutNavItem = WaitForDescendantByAutomationId(
        automation,
        rootElement,
        L"AboutNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(aboutNavItem.get(), L"About navigation item was not found.");
    ActivateElement(aboutNavItem.get());

    Assert::IsNotNull(
        WaitForDescendantByAutomationId(
            automation,
            rootElement,
            L"AboutSectionTitleText",
            std::chrono::seconds(10))
            .get(),
        L"About section title did not appear.");
}

void NavigateForSection(
    ScreenshotSection section,
    IUIAutomation* automation,
    IUIAutomationElement* rootElement,
    IUIAutomationElement* desktopRoot,
    ScreenshotSeedData const& seedData)
{
    switch (section)
    {
    case ScreenshotSection::Library:
        NavigateToLibrary(automation, rootElement, seedData);
        break;
    case ScreenshotSection::Queue:
        NavigateToQueue(automation, rootElement, seedData);
        break;
    case ScreenshotSection::History:
        NavigateToHistory(automation, rootElement, seedData);
        break;
    case ScreenshotSection::Settings:
        NavigateToSettings(automation, rootElement, desktopRoot, seedData);
        break;
    case ScreenshotSection::About:
        NavigateToAbout(automation, rootElement);
        break;
    }
}
} // namespace

TEST_CLASS(PackagedShellStoreAssetTests){
    public :
        S2S_PACKAGED_UI_MANUAL_STORE_ASSET_ATTRIBUTES(CaptureStoreSectionScreenshots)
            TEST_METHOD(CaptureStoreSectionScreenshots){
                winrt::init_apartment(winrt::apartment_type::single_threaded);
EnablePerMonitorDpiAwarenessForCapture();
ScopedGdiPlusSession const gdiplusSession;

auto const outputDirectory = ResolveScreenshotOutputDirectory();
if (outputDirectory.empty())
{
    Logger::WriteMessage(
        L"Skipping manual store screenshot capture because "
        L"STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR was not set.\n");
    return;
}

auto const screenshotWidth = ReadPositiveIntEnvironmentVariable(
    kStoreScreenshotWidthEnv,
    kDefaultScreenshotWidth);
auto const screenshotHeight = ReadPositiveIntEnvironmentVariable(
    kStoreScreenshotHeightEnv,
    kDefaultScreenshotHeight);
auto const requestedSections = ResolveRequestedSections();

TemporaryDirectory temp(L"store_screenshot_capture");
auto const seedData = SeedScreenshotState(temp);
auto const settingsNamespace =
    std::wstring(L"store_screenshot_capture_") + temp.Path().filename().wstring();

ScopedPackagedLaunchOverrides launchOverrides(
    seedData.stateRoot.wstring(),
    settingsNamespace,
    L"",
    true,
    true);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for screenshot capture.");

auto windowHandle = WaitForProcessWindow(
    process.ProcessId(),
    std::chrono::seconds(20));
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for screenshot capture.");

auto const closeProcess = wil::scope_exit([&]() noexcept
                                          { process.Close(windowHandle); });

ResizeWindowForCapture(windowHandle, screenshotWidth, screenshotHeight);

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

for (auto const section : requestedSections)
{
    NavigateForSection(
        section,
        automation.get(),
        rootElement.get(),
        desktopRoot.get(),
        seedData);

    ::BringWindowToTop(windowHandle);
    ::SetForegroundWindow(windowHandle);
    ::RedrawWindow(
        windowHandle,
        nullptr,
        nullptr,
        RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    WaitForAutomationRetrySlice(kCaptureSettleDelay);

    auto const outputPath =
        outputDirectory / ScreenshotFileNameForSection(section);
    CaptureWindowToPng(windowHandle, outputPath);

    auto message = std::wstring(L"Saved screenshot: ") +
                   outputPath.wstring() +
                   L"\n";
    Logger::WriteMessage(message.c_str());
}
} // namespace Stereo2Spatial::Tests
}
;
} // namespace Stereo2Spatial::Tests
