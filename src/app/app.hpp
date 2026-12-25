#pragma once

#include "app/camera.hpp"
#include "app/face_tracker.hpp"
#include "app/text_font.hpp"
#include "core/clock.hpp"
#include "core/controller.hpp"
#include "core/eye_recording.hpp"
#include "core/frame_rate.hpp"
#include "core/key_press.hpp"
#include "core/preview_key.hpp"
#include "core/settings.hpp"
#include "core/settings_menu.hpp"
#include "core/settings_watcher.hpp"
#include "core/wink_counter.hpp"
#include "core/wink_setup.hpp"

#include <opencv2/core.hpp>

#include <filesystem>
#include <future>
#include <optional>
#include <string>
#include <string_view>

namespace libero
{

inline constexpr const char* kAppName = "LiberoScroller";

// The camera loop: track the face, turn winks into scroll commands and show the
// preview window.
class App
{
  public:
    // Reads the settings and the font, which throws if either is broken, and
    // starts loading the face models in the background, so the window can open
    // at once. The models and the font are in `resourceDir`.
    App(const std::filesystem::path& settingsFile, const std::filesystem::path& resourceDir);

    // Runs until the user presses Esc or closes the preview window.
    void run();

  private:
    // The starting screen until the models are ready, then onFrame or onCameraLost.
    cv::Mat nextPreview(bool live, cv::Mat& frame);
    // The tracker once its models have loaded, else null. Rethrows the error if
    // loading failed.
    FaceTracker* loadedTracker();
    // Tracks one camera frame, runs the command it completes and returns the preview.
    cv::Mat onFrame(FaceTracker& tracker, cv::Mat& frame, double scale);
    // Drops the wink count and returns the preview shown while the camera is away.
    cv::Mat onCameraLost(double scale);
    // The key the user pressed in the preview within `delayMs`.
    PreviewKey nextKey(int delayMs);
    void execute(Command command, Clock::time_point now);
    // The wheel scrolls the window under the mouse pointer, the Page keys the window
    // with the keyboard focus.
    void scroll(bool up, Clock::time_point now);
    // Turns the wheel by `units` of a notch, or with scroll_by_page presses Page
    // Down for a step.
    void scrollOnItsOwn(int units, Clock::time_point now);
    // Presses a key for the window the user works in. If the preview has the keyboard,
    // as right after the start, it first passes that on.
    void press(const KeyPress& key, Clock::time_point now);
    // Applies an edit of settings.yml once it can be read.
    void reloadSettings(Clock::time_point now);
    // Opens the settings window, or where there is none the settings menu. What
    // they save arrives through the settings file.
    void editSettings();
    // Passes a key to the settings menu, and saves and closes it when it is done.
    void useMenu(PreviewKey key, Clock::time_point now);
    // Applies and saves the settings the setup fitted to the user's winks.
    void finishSetup(const WinkSetup& setup, Clock::time_point now);
    // Starts recording the eyes, or stops and says where the recording is.
    void toggleRecording(Clock::time_point now);
    // Shows the texts in the language the settings ask for.
    void applyLanguage();
    // Has the OS start the app at sign-in, or not, as the settings say.
    void applyStartAtLogin(Clock::time_point now);
    // The camera image's size in the preview, and the preview's size, which is a
    // strip when compact. Both are in logical pixels.
    cv::Size imageSize() const;
    cv::Size previewSize() const;
    // Shows `text` in place of the help for a moment.
    void showNote(std::string text, Clock::time_point now);
    // A settings error, or a note while it is shown.
    std::string_view notice(Clock::time_point now) const;

    // Watching starts before the first read, so that no edit slips in between.
    SettingsWatcher settingsFile_;
    Settings settings_;
    TextFont font_;
    std::future<FaceTracker> loading_;
    std::optional<FaceTracker> tracker_;
    // While it is open the app neither tracks nor scrolls.
    std::optional<SettingsMenu> menu_;
    Camera camera_;
    Controller controller_;
    FrameRate frameRate_;
    // While recording, the eyes of each frame go here, next to settings.yml.
    std::optional<EyeRecorder> recorder_;
    std::filesystem::path recordingFile_;
    Command lastCommand_ = Command::None;
    Clock::time_point lastCommandAt_{};
    Clock::time_point keyPressedAt_{};
    std::string note_;
    Clock::time_point noteAt_{};
    cv::Size frameSize_{4, 3}; // of the last camera frame, for its shape
};

} // namespace libero
