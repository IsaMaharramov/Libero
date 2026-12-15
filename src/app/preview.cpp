#include "app/preview.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <string>

namespace libero
{
namespace
{

using Milliseconds = std::chrono::duration<double, std::milli>;

const cv::Scalar kWhite{255, 255, 255};
const cv::Scalar kBlack{0, 0, 0};
const cv::Scalar kGreen{90, 210, 90};
const cv::Scalar kAmber{0, 190, 255};
const cv::Scalar kGrey{130, 130, 130};

std::string statusText(const PreviewState& state)
{
    if (!state.landmarks)
        return "No face in view";
    if (state.calibrating)
        return "Calibrating: keep your eyes open";

    const HoldGesture& gesture = state.gesture;
    switch (gesture.armed())
    {
    case Command::ScrollDown:
        return "Open eyes: scroll down";
    case Command::ScrollUp:
        return "Open eyes: scroll up";
    case Command::TogglePause:
        return gesture.paused() ? "Open eyes: resume" : "Open eyes: pause";
    case Command::None:
        break;
    }
    if (gesture.held(state.now) > HoldGesture::Clock::duration::zero())
        return "Eyes closed";
    return gesture.paused() ? "Paused" : "Ready";
}

void drawStatus(cv::Mat& image, const std::string& text)
{
    const cv::Point origin{10, 28};
    cv::putText(image, text, origin, cv::FONT_HERSHEY_SIMPLEX, 0.7, kBlack, 4, cv::LINE_AA);
    cv::putText(image, text, origin, cv::FONT_HERSHEY_SIMPLEX, 0.7, kWhite, 2, cv::LINE_AA);
}

void drawEyes(cv::Mat& image, const Landmarks& landmarks, double scale)
{
    for (const std::size_t begin : kEyeBegins)
        for (std::size_t i = begin; i < begin + kPointsPerEye; ++i)
            cv::circle(image, landmarks[i] * scale, 2, kGreen, cv::FILLED, cv::LINE_AA);
}

// A bar that fills while the eyes stay closed, with a tick at each command threshold.
void drawHoldBar(cv::Mat& image, const HoldGesture& gesture, HoldGesture::Clock::time_point now)
{
    const double held = Milliseconds(gesture.held(now)).count();
    if (held <= 0.0)
        return;

    const HoldTimings& timings = gesture.timings();
    const double total = Milliseconds(timings.cancel).count();
    const int left = 10;
    const int width = image.cols - 2 * left;
    const int y = image.rows - 12;
    const auto xAt = [&](double ms) { return left + cvRound(width * std::min(ms / total, 1.0)); };

    cv::line(image, {left, y}, {left + width, y}, kGrey, 6);
    cv::line(image, {left, y}, {xAt(held), y}, kAmber, 6);
    for (const auto mark : {timings.scrollDown, timings.scrollUp, timings.togglePause})
    {
        const int x = xAt(Milliseconds(mark).count());
        cv::line(image, {x, y - 7}, {x, y + 7}, kWhite, 2);
    }
}

} // namespace

cv::Mat renderPreview(const cv::Mat& frame, int width, const PreviewState& state)
{
    const double scale = static_cast<double>(width) / frame.cols;
    cv::Mat image;
    cv::resize(frame, image, {}, scale, scale, cv::INTER_AREA);

    if (state.landmarks)
        drawEyes(image, *state.landmarks, scale);
    drawHoldBar(image, state.gesture, state.now);
    drawStatus(image, statusText(state));
    return image;
}

} // namespace libero
