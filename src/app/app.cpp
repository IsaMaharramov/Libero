#include "app/app.hpp"

#include "app/keys.hpp"
#include "app/preview.hpp"
#include "app/preview_text.hpp"
#include "core/eye_aspect_ratio.hpp"
#include "platform/platform.hpp"
#include "platform/settings_dialog.hpp"

#include <opencv2/core/utility.hpp>
#include <opencv2/highgui.hpp>

#include <chrono>
#include <exception>
#include <future>
#include <optional>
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

cv::Mat startingScreen(cv::Size size, double scale, std::string_view notice)
{
    return renderMessage(size, scale, describeLoading(notice));
}

std::optional<PerEye<double>> measureEyes(const std::optional<Landmarks>& landmarks)
{
    if (!landmarks)
        return std::nullopt;
    return eyeAspectRatios(*landmarks);
}

// The wheel scrolls the window under the mouse pointer, the Page keys the window
// with the keyboard focus.
void scroll(bool up, const Settings& settings)
{
    if (settings.scrollByPage)
        platform::pressKey(up ? platform::Key::PageUp : platform::Key::PageDown);
    else
        platform::scrollWheel(up ? settings.scrollNotches : -settings.scrollNotches);
}

// Scrolling on its own turns the wheel by `units` of a notch, or with
// scroll_by_page presses Page Down for a step.
void scrollOnItsOwn(int units, const Settings& settings)
{
    if (settings.scrollByPage)
        platform::pressKey(platform::Key::PageDown);
    else
        platform::turnWheel(-units);
}

} // namespace

App::App(const std::filesystem::path& settingsFile, const std::filesystem::path& modelDir)
    : settingsFile_(settingsFile), settings_(loadSettings(settingsFile)),
      loading_(std::async(std::launch::async, [modelDir] { return FaceTracker(modelDir); })),
      camera_(settings_.camera), controller_(settings_),
      previewSize_(settings_.previewWidth, settings_.previewWidth * 3 / 4)
{
    if (settings_.runSetup)
        controller_.startSetup();
    applyStartAtLogin(Clock::now());
}

void App::run()
{
    // Following one face takes a few milliseconds per frame: too little to split
    // between threads, which would cost several times the work in CPU time.
    cv::setNumThreads(1);

    cv::namedWindow(kAppName, cv::WINDOW_AUTOSIZE);
    platform::keepOnTop(kAppName, settings_.alwaysOnTop);
    platform::setWindowIcon(kAppName);
    // The window shows up before the camera opens, which can take a second.
    cv::imshow(kAppName,
               startingScreen(previewSize_, platform::displayScale(kAppName), notice(Clock::now())));
    cv::waitKey(1);

    cv::Mat frame;
    for (;;)
    {
        reloadSettings(Clock::now());
        const bool live = camera_.read(frame);
        cv::imshow(kAppName, nextPreview(live, frame));
        const PreviewKey key = readKey(cv::waitKeyEx(live ? 1 : kIdleDelayMs));
        if (windowClosed() || (key == PreviewKey::Escape && !menu_))
            break;
        if (menu_)
            useMenu(key, Clock::now());
        else if (key == PreviewKey::Settings)
            editSettings();
    }
    // The app waits for face models still loading before it ends, so the window
    // goes first rather than freezing until then.
    cv::destroyAllWindows();
}

cv::Mat App::nextPreview(bool live, cv::Mat& frame)
{
    // Read for every frame, as the window can be moved to a screen with another scale.
    const double scale = platform::displayScale(kAppName);
    if (menu_)
        return renderMenu(previewSize_, scale, *menu_);
    FaceTracker* tracker = loadedTracker();
    if (!tracker)
        return startingScreen(previewSize_, scale, notice(Clock::now()));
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
    execute(controller_.update(measureEyes(landmarks), now), now);
    if (const int units = controller_.autoScrollMove(); units > 0)
        scrollOnItsOwn(units, settings_);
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
    };
    previewSize_ = {settings_.previewWidth, settings_.previewWidth * frame.rows / frame.cols};
    return renderPreview(frame, settings_.previewWidth, scale, state);
}

cv::Mat App::onCameraLost(double scale)
{
    controller_.cancel();
    frameRate_ = {};
    return renderMessage(previewSize_, scale, describeCameraWait(settings_.camera, notice(Clock::now())));
}

void App::execute(Command command, Clock::time_point now)
{
    if (command == Command::None)
        return;
    lastCommand_ = command;
    lastCommandAt_ = now;
    if (command == Command::ScrollDown || command == Command::ScrollUp)
        scroll(command == Command::ScrollUp, settings_);
}

void App::reloadSettings(Clock::time_point now)
{
    const std::optional<Settings> next = settingsFile_.poll(now);
    if (!next || *next == settings_)
        return;
    if (next->camera != settings_.camera)
        camera_.switchTo(next->camera);
    if (next->alwaysOnTop != settings_.alwaysOnTop)
        platform::keepOnTop(kAppName, next->alwaysOnTop);
    controller_.configure(*next);
    if (next->runSetup && !controller_.setup())
        controller_.startSetup();
    // The next camera frame sets the height; until then the shape stays.
    previewSize_ = {next->previewWidth, next->previewWidth * previewSize_.height / previewSize_.width};
    const bool startAtLoginChanged = next->startAtLogin != settings_.startAtLogin;
    settings_ = *next;
    showNote("Settings updated", now);
    if (startAtLoginChanged)
        applyStartAtLogin(now);
}

void App::editSettings()
{
    if (!platform::showSettingsDialog(kAppName, settingsFile_.file(), settings_))
        menu_.emplace(settings_);
}

void App::useMenu(PreviewKey key, Clock::time_point now)
{
    const SettingsMenu::Action action = menu_->press(key);
    if (action == SettingsMenu::Action::None)
        return;
    if (action == SettingsMenu::Action::Save)
    {
        try
        {
            saveSettings(settingsFile_.file(), menu_->edited());
        }
        catch (const std::exception& error)
        {
            showNote(error.what(), now);
        }
    }
    menu_.reset();
    // Winks from before the menu opened were not meant to be continued.
    controller_.cancel();
}

// The settings stay fitted for this run even if they cannot be saved.
void App::finishSetup(const WinkSetup& setup, Clock::time_point now)
{
    Settings fitted = setup.fitted(settings_);
    fitted.runSetup = false;
    controller_.configure(fitted);
    settings_ = fitted;
    try
    {
        saveSettings(settingsFile_.file(), fitted);
        showNote(setup.winks() > 0 ? "Setup done, settings saved"
                                   : "Setup saw no winks. Press S to run it again",
                 now);
    }
    catch (const std::exception& error)
    {
        showNote(error.what(), now);
    }
}

// At every start, so the OS follows the app to wherever it was moved. A failure
// shows in the preview and leaves the app running.
void App::applyStartAtLogin(Clock::time_point now)
{
    try
    {
        platform::setStartAtLogin(settings_.startAtLogin);
    }
    catch (const std::exception& error)
    {
        showNote(error.what(), now);
    }
}

void App::showNote(std::string text, Clock::time_point now)
{
    note_ = std::move(text);
    noteAt_ = now;
}

std::string_view App::notice(Clock::time_point now) const
{
    if (!settingsFile_.error().empty())
        return settingsFile_.error();
    return now - noteAt_ < kNoteShownFor ? std::string_view(note_) : std::string_view();
}

} // namespace libero
