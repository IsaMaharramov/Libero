#pragma once

#include "app/face_tracker.hpp"
#include "core/clock.hpp"
#include "core/controller.hpp"
#include "core/frame_rate.hpp"
#include "core/settings.hpp"
#include "core/wink_counter.hpp"

#include <opencv2/core.hpp>

#include <filesystem>
#include <future>
#include <optional>

namespace libero
{

inline constexpr const char* kAppName = "LiberoScroller";

// The camera loop: track the face, turn winks into scroll commands and show the
// preview window.
class App
{
  public:
    // Starts loading the face models in the background, so the window can open at once.
    App(const Settings& settings, const std::filesystem::path& modelDir);

    // Runs until the user presses Esc or closes the preview window.
    void run();

  private:
    // The starting screen until the models are ready, then onFrame or onCameraLost.
    cv::Mat nextPreview(bool live, cv::Mat& frame);
    // True once the face models have loaded. Rethrows the error if loading failed.
    bool trackerReady();
    // Tracks one camera frame, runs the command it completes and returns the preview.
    cv::Mat onFrame(cv::Mat& frame);
    // Drops the wink count and returns the preview shown while the camera is away.
    cv::Mat onCameraLost();
    void execute(Command command, Clock::time_point now);

    Settings settings_;
    std::future<FaceTracker> loading_;
    std::optional<FaceTracker> tracker_;
    Controller controller_;
    FrameRate frameRate_;
    Command lastCommand_ = Command::None;
    Clock::time_point lastCommandAt_{};
    cv::Size previewSize_;
};

} // namespace libero
