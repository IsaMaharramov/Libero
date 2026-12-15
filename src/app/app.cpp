#include "app/app.hpp"

#include "app/camera.hpp"
#include "app/preview.hpp"
#include "core/eye_aspect_ratio.hpp"
#include "platform/platform.hpp"

#include <opencv2/highgui.hpp>

#include <chrono>
#include <string>

namespace libero
{
namespace
{

constexpr int kEscapeKey = 27;
constexpr auto kFaceLostTimeout = std::chrono::seconds(1);
// How long the preview names the command that just ran.
constexpr auto kCommandShownFor = std::chrono::milliseconds(1500);
// With no camera there is nothing to track, so the loop only keeps the window alive.
constexpr int kIdleDelayMs = 100;

bool windowClosed()
{
    return cv::getWindowProperty(kAppName, cv::WND_PROP_VISIBLE) < 1.0;
}

} // namespace

App::App(const Settings& settings, const std::filesystem::path& modelDir)
    : settings_(settings), tracker_(modelDir), eyes_(settings.eyes), winks_(settings.winks),
      previewSize_(settings.previewWidth, settings.previewWidth * 3 / 4)
{
}

void App::run()
{
    Camera camera(settings_.camera);
    cv::namedWindow(kAppName, cv::WINDOW_AUTOSIZE);
    cv::setWindowProperty(kAppName, cv::WND_PROP_TOPMOST, settings_.alwaysOnTop ? 1.0 : 0.0);

    cv::Mat frame;
    for (;;)
    {
        const bool live = camera.read(frame);
        cv::imshow(kAppName, live ? onFrame(frame) : onCameraLost());
        if (cv::waitKey(live ? 1 : kIdleDelayMs) == kEscapeKey || windowClosed())
            return;
    }
}

cv::Mat App::onFrame(cv::Mat& frame)
{
    const auto now = Clock::now();
    frameRate_.tick(now);

    cv::flip(frame, frame, 1);
    const auto landmarks = tracker_.track(frame);
    process(landmarks, now);

    const PreviewState state{
        .landmarks = landmarks,
        .eyes = eyes_,
        .winks = winks_,
        .lastCommand = now - lastCommandAt_ < kCommandShownFor ? lastCommand_ : Command::None,
        .fps = frameRate_.fps(),
    };
    cv::Mat preview = renderPreview(frame, settings_.previewWidth, state);
    previewSize_ = preview.size();
    return preview;
}

cv::Mat App::onCameraLost()
{
    winks_.cancel();
    frameRate_ = {};
    return renderMessage(previewSize_, "Waiting for camera " + std::to_string(settings_.camera),
                         "Close other apps that use the camera");
}

void App::process(const std::optional<Landmarks>& landmarks, Clock::time_point now)
{
    if (!landmarks)
    {
        if (now - lastFaceSeen_ > kFaceLostTimeout)
            winks_.cancel();
        return;
    }
    lastFaceSeen_ = now;

    const bool closed = eyes_.update(eyeAspectRatios(*landmarks), now);
    if (!eyes_.calibrated())
        return;

    const Command command = winks_.update(closed, now);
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
