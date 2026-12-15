#include "app/app.hpp"

#include "app/camera.hpp"
#include "app/preview.hpp"
#include "core/eye_aspect_ratio.hpp"
#include "platform/platform.hpp"

#include <opencv2/core/utility.hpp>
#include <opencv2/highgui.hpp>

#include <chrono>
#include <future>
#include <optional>
#include <string>

namespace libero
{
namespace
{

constexpr int kEscapeKey = 27;
// How long the preview names the command that just ran.
constexpr auto kCommandShownFor = std::chrono::milliseconds(1500);
// With no camera there is nothing to track, so the loop only keeps the window alive.
constexpr int kIdleDelayMs = 100;

bool windowClosed()
{
    return cv::getWindowProperty(kAppName, cv::WND_PROP_VISIBLE) < 1.0;
}

cv::Mat startingScreen(cv::Size size, double scale)
{
    return renderMessage(size, scale, {"Starting", "Loading the face models"});
}

std::optional<PerEye<double>> measureEyes(const std::optional<Landmarks>& landmarks)
{
    if (!landmarks)
        return std::nullopt;
    return eyeAspectRatios(*landmarks);
}

} // namespace

App::App(const Settings& settings, const std::filesystem::path& modelDir)
    : settings_(settings),
      loading_(std::async(std::launch::async, [modelDir] { return FaceTracker(modelDir); })),
      controller_(settings), previewSize_(settings.previewWidth, settings.previewWidth * 3 / 4)
{
}

void App::run()
{
    // Following one face takes a few milliseconds per frame: too little to split
    // between threads, which would cost several times the work in CPU time.
    cv::setNumThreads(1);

    cv::namedWindow(kAppName, cv::WINDOW_AUTOSIZE);
    cv::setWindowProperty(kAppName, cv::WND_PROP_TOPMOST, settings_.alwaysOnTop ? 1.0 : 0.0);
    platform::setWindowIcon(kAppName);
    // The window shows up before the camera opens, which can take a second.
    cv::imshow(kAppName, startingScreen(previewSize_, platform::displayScale(kAppName)));
    cv::waitKey(1);

    Camera camera(settings_.camera);
    cv::Mat frame;
    for (;;)
    {
        const bool live = camera.read(frame);
        cv::imshow(kAppName, nextPreview(live, frame));
        if (cv::waitKey(live ? 1 : kIdleDelayMs) == kEscapeKey || windowClosed())
            return;
    }
}

cv::Mat App::nextPreview(bool live, cv::Mat& frame)
{
    // Read for every frame, as the window can be moved to a screen with another scale.
    const double scale = platform::displayScale(kAppName);
    FaceTracker* tracker = loadedTracker();
    if (!tracker)
        return startingScreen(previewSize_, scale);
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

    const PreviewState state{
        .landmarks = landmarks,
        .eyes = controller_.eyes(),
        .winks = controller_.winks(),
        .lastCommand = now - lastCommandAt_ < kCommandShownFor ? lastCommand_ : Command::None,
        .fps = frameRate_.fps(),
    };
    previewSize_ = {settings_.previewWidth, settings_.previewWidth * frame.rows / frame.cols};
    return renderPreview(frame, settings_.previewWidth, scale, state);
}

cv::Mat App::onCameraLost(double scale)
{
    controller_.cancel();
    frameRate_ = {};
    const PreviewText text{"Waiting for camera " + std::to_string(settings_.camera),
                           "Close other apps that use the camera"};
    return renderMessage(previewSize_, scale, text);
}

void App::execute(Command command, Clock::time_point now)
{
    if (command == Command::None)
        return;
    lastCommand_ = command;
    lastCommandAt_ = now;

    if (command == Command::ScrollDown)
        platform::scrollWheel(-settings_.scrollNotches);
    else if (command == Command::ScrollUp)
        platform::scrollWheel(settings_.scrollNotches);
}

} // namespace libero
