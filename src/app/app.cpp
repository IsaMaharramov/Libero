#include "app/app.hpp"

#include "app/preview.hpp"
#include "core/eye_aspect_ratio.hpp"
#include "platform/platform.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>

#include <stdexcept>
#include <string>

namespace libero
{
namespace
{

constexpr const char* kWindowTitle = "LiberoScroller";
constexpr int kEscapeKey = 27;
constexpr auto kFaceLostTimeout = std::chrono::seconds(1);

// One beep per step, so a user with closed eyes can count where the hold has reached.
int beepsFor(Command command)
{
    switch (command)
    {
    case Command::ScrollDown:
        return 1;
    case Command::ScrollUp:
        return 2;
    case Command::TogglePause:
        return 3;
    case Command::None:
        break;
    }
    return 0;
}

bool windowClosed()
{
    return cv::getWindowProperty(kWindowTitle, cv::WND_PROP_VISIBLE) < 1.0;
}

} // namespace

App::App(const Settings& settings, const std::filesystem::path& modelDir)
    : settings_(settings), tracker_(modelDir), eyes_(settings.eyes), gesture_(settings.hold)
{
}

void App::run()
{
    cv::VideoCapture camera(settings_.camera);
    if (!camera.isOpened())
        throw std::runtime_error("Cannot open camera " + std::to_string(settings_.camera) +
                                 ". Check that no other app is using it.");

    cv::namedWindow(kWindowTitle, cv::WINDOW_AUTOSIZE);
    cv::setWindowProperty(kWindowTitle, cv::WND_PROP_TOPMOST, settings_.alwaysOnTop ? 1.0 : 0.0);

    cv::Mat frame;
    while (camera.read(frame))
    {
        cv::flip(frame, frame, 1);
        const auto now = Clock::now();
        const auto landmarks = tracker_.track(frame);
        process(landmarks, now);

        const PreviewState state{
            .landmarks = landmarks, .gesture = gesture_, .calibrating = !eyes_.calibrated(), .now = now};
        cv::imshow(kWindowTitle, renderPreview(frame, settings_.previewWidth, state));
        if (cv::waitKey(1) == kEscapeKey || windowClosed())
            return;
    }
    throw std::runtime_error("The camera stopped sending frames.");
}

void App::process(const std::optional<Landmarks>& landmarks, Clock::time_point now)
{
    if (!landmarks)
    {
        if (now - lastFaceSeen_ > kFaceLostTimeout)
            gesture_.cancel();
        return;
    }
    lastFaceSeen_ = now;

    const bool closed = eyes_.update(eyeAspectRatio(*landmarks));
    if (!eyes_.calibrated())
        return;

    const Command command = gesture_.update(closed, now);
    announceArmedCommand();
    if (command == Command::ScrollDown)
        platform::scrollWheel(-settings_.scrollNotches);
    else if (command == Command::ScrollUp)
        platform::scrollWheel(settings_.scrollNotches);
}

void App::announceArmedCommand()
{
    const Command armed = gesture_.armed();
    if (armed == lastArmed_)
        return;

    lastArmed_ = armed;
    if (settings_.sound && armed != Command::None)
        platform::beep(beepsFor(armed));
}

} // namespace libero
