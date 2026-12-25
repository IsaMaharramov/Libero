#include "app/app.hpp"

#include "app/keys.hpp"
#include "app/preview.hpp"
#include "app/preview_text.hpp"
#include "core/eye_aspect_ratio.hpp"
#include "core/language.hpp"
#include "platform/platform.hpp"

#include <opencv2/core/utility.hpp>
#include <opencv2/highgui.hpp>

#include <chrono>
#include <future>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace libero
{
namespace
{

// How long the preview names the command that just ran.
constexpr auto kCommandShownFor = std::chrono::milliseconds(1500);
// How long it shows a note, such as that new settings apply.
constexpr auto kNoteShownFor = std::chrono::seconds(3);
// How soon a key that a wink presses arrives in the preview, if that has the keyboard.
constexpr auto kOwnKeyTime = std::chrono::milliseconds(500);
// With no camera there is nothing to track, so the loop only keeps the window alive.
constexpr int kIdleDelayMs = 100;

// Windows and macOS tell whether the window is visible. GTK always answers -1
// there, but it reports the window's sizing until the window is gone.
bool windowClosed()
{
    const double visible = cv::getWindowProperty(kAppName, cv::WND_PROP_VISIBLE);
    if (visible >= 0.0)
        return visible < 1.0;
    return cv::getWindowProperty(kAppName, cv::WND_PROP_AUTOSIZE) < 0.0;
}

EyeRatios measureEyes(const std::optional<Landmarks>& landmarks)
{
    if (!landmarks)
        return std::nullopt;
    return eyeAspectRatios(*landmarks);
}

} // namespace

App::App(const std::filesystem::path& settingsFile, const std::filesystem::path& resourceDir)
    : settingsFile_(settingsFile), settings_(loadSettings(settingsFile)),
      font_(resourceDir / "fonts" / "DejaVuSans-Bold.ttf"),
      loading_(std::async(std::launch::async, [resourceDir] { return FaceTracker(resourceDir / "models"); })),
      camera_(settings_.camera), controller_(settings_),
      recordingFile_(settingsFile.parent_path() / "eye-recording.csv")
{
    applyLanguage();
    if (settings_.runSetup)
        controller_.startSetup();
    applyStartAtLogin(Clock::now());
}

void App::run()
{
    // Following one face takes about ten milliseconds per frame. Threads would
    // save little of that and cost several times the work in CPU time.
    cv::setNumThreads(1);

    cv::namedWindow(kAppName, cv::WINDOW_AUTOSIZE);
    platform::keepOnTop(kAppName, settings_.alwaysOnTop);
    platform::setWindowIcon(kAppName);
    // The window shows up before the camera opens, which can take a second.
    cv::imshow(kAppName, renderMessage(previewSize(), platform::displayScale(kAppName), font_,
                                       describeLoading(notice(Clock::now())), settings_.compactPreview));
    cv::waitKey(1);

    cv::Mat frame;
    for (;;)
    {
        reloadSettings(Clock::now());
        const bool live = camera_.read(frame);
        cv::imshow(kAppName, nextPreview(live, frame));
        const PreviewKey key = nextKey(live ? 1 : kIdleDelayMs);
        if (windowClosed() || (key == PreviewKey::Escape && !menu_))
            break;
        if (menu_)
            useMenu(key, Clock::now());
        else if (key == PreviewKey::Settings)
            editSettings();
        else if (key == PreviewKey::Record)
            toggleRecording(Clock::now());
    }
    // The app waits for face models still loading before it ends, so the window
    // goes first rather than freezing until then.
    cv::destroyAllWindows();
}

PreviewKey App::nextKey(int delayMs)
{
    const int code = platform::latinLetter(cv::waitKeyEx(delayMs));
    const auto now = Clock::now();
    if (code >= 0 && now - keyPressedAt_ < kOwnKeyTime)
    {
        // Otherwise a wink for Escape would close the app.
        showNote(tr("Click the window that should get the keys"), now);
        return PreviewKey::None;
    }
    return readKey(code);
}

cv::Mat App::nextPreview(bool live, cv::Mat& frame)
{
    // Read for every frame, as the window can be moved to a screen with another scale.
    const double scale = platform::displayScale(kAppName);
    if (menu_)
        return renderMenu(imageSize(), scale, font_, *menu_);
    FaceTracker* tracker = loadedTracker();
    if (!tracker)
        return renderMessage(previewSize(), scale, font_, describeLoading(notice(Clock::now())),
                             settings_.compactPreview);
    return live ? onFrame(*tracker, frame, scale) : onCameraLost(scale);
}

FaceTracker* App::loadedTracker()
{
    if (!tracker_ && loading_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        tracker_.emplace(loading_.get());
    return tracker_ ? &*tracker_ : nullptr;
}

cv::Mat App::onFrame(FaceTracker& tracker, cv::Mat& frame, double scale)
{
    const auto now = Clock::now();
    frameRate_.tick(now);

    cv::flip(frame, frame, 1);
    const auto landmarks = tracker.track(frame, now);
    const EyeRatios ratios = measureEyes(landmarks);
    if (recorder_)
        recorder_->add(ratios, now);
    execute(controller_.update(ratios, now), now);
    if (const int units = controller_.autoScrollMove(); units > 0)
        scrollOnItsOwn(units, now);
    if (const auto setup = controller_.takeFinishedSetup())
        finishSetup(*setup, now);

    const PreviewState state{
        .landmarks = landmarks,
        .eyes = controller_.eyes(),
        .winks = controller_.winks(),
        .lastCommand = now - lastCommandAt_ < kCommandShownFor ? lastCommand_ : Command::None,
        .fps = frameRate_.fps(),
        .notice = notice(now),
        .showEyeOpenness = settings_.showEyeOpenness,
        .autoScrollInterval = controller_.autoScroll().interval(),
        .scrollByPage = settings_.scrollByPage,
        .setup = controller_.setup(),
        .compact = settings_.compactPreview,
    };
    frameSize_ = frame.size();
    return renderPreview(frame, settings_.previewWidth, scale, font_, state);
}

cv::Mat App::onCameraLost(double scale)
{
    controller_.cancel();
    frameRate_ = {};
    return renderMessage(previewSize(), scale, font_,
                         describeCameraWait(settings_.camera, notice(Clock::now())),
                         settings_.compactPreview);
}

void App::showNote(std::string text, Clock::time_point now)
{
    note_ = std::move(text);
    noteAt_ = now;
}

void App::toggleRecording(Clock::time_point now)
{
    try
    {
        if (!recorder_)
        {
            recorder_.emplace(recordingFile_, settings_);
            showNote(tr("Recording the eyes. Press R to stop."), now);
            return;
        }
        recorder_->finish();
        showNote(trFormat("Saved {} next to settings.yml", recordingFile_.filename().string()), now);
    }
    catch (const std::runtime_error& error)
    {
        showNote(error.what(), now);
    }
    recorder_.reset();
}

cv::Size App::imageSize() const
{
    const int width = settings_.previewWidth;
    return {width, width * frameSize_.height / frameSize_.width};
}

cv::Size App::previewSize() const
{
    return settings_.compactPreview ? cv::Size(settings_.previewWidth, kCompactPreviewHeight) : imageSize();
}

std::string_view App::notice(Clock::time_point now) const
{
    if (!settingsFile_.error().empty())
        return settingsFile_.error();
    return now - noteAt_ < kNoteShownFor ? std::string_view(note_) : std::string_view();
}

} // namespace libero
