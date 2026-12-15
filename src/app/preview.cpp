#include "app/preview.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <string>

namespace libero
{
namespace
{

constexpr int kMargin = 10;
constexpr int kFont = cv::FONT_HERSHEY_SIMPLEX;
const cv::Scalar kWhite{255, 255, 255};
const cv::Scalar kBlack{0, 0, 0};
const cv::Scalar kGreen{90, 210, 90};
const cv::Scalar kAmber{0, 190, 255};

std::string commandName(Command command, bool paused)
{
    switch (command)
    {
    case Command::ScrollDown:
        return "scroll down";
    case Command::ScrollUp:
        return "scroll up";
    case Command::TogglePause:
        return paused ? "resume" : "pause";
    case Command::None:
        break;
    }
    return {};
}

std::string statusText(const PreviewState& state)
{
    if (!state.landmarks)
        return "No face in view";
    if (!state.eyes.calibrated())
        return "Calibrating: keep your eyes open";

    const WinkCounter& winks = state.winks;
    if (winks.count() == 0)
        return winks.paused() ? "Paused" : "Ready";

    std::string text = std::to_string(winks.count()) + (winks.count() == 1 ? " wink" : " winks");
    if (const std::string name = commandName(winks.pending(), winks.paused()); !name.empty())
        text += ": " + name;
    return text;
}

std::string helpText(const WinkCounter& winks)
{
    const WinkRules& rules = winks.rules();
    if (winks.paused())
        return "Wink " + std::to_string(rules.togglePause) + " times to resume";
    return "Winks: " + std::to_string(rules.scrollDown) + " down, " + std::to_string(rules.scrollUp) +
           " up, " + std::to_string(rules.togglePause) + " pause";
}

// White text with a dark outline, shrunk if needed to fit the image width.
void drawText(cv::Mat& image, const std::string& text, int y, double scale)
{
    int baseline = 0;
    const int width = cv::getTextSize(text, kFont, scale, 2, &baseline).width;
    scale *= std::min(1.0, static_cast<double>(image.cols - 2 * kMargin) / width);

    const cv::Point origin{kMargin, y};
    cv::putText(image, text, origin, kFont, scale, kBlack, 4, cv::LINE_AA);
    cv::putText(image, text, origin, kFont, scale, kWhite, 2, cv::LINE_AA);
}

// Each eye's outline turns amber while that eye counts as closed.
void drawEyes(cv::Mat& image, const Landmarks& landmarks, const EyePair& eyes, double scale)
{
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
    {
        const cv::Scalar color = eyes.closed(eye) ? kAmber : kGreen;
        for (std::size_t i = 0; i < kPointsPerEye; ++i)
            cv::circle(image, landmarks[kEyeBegins[eye] + i] * scale, 2, color, cv::FILLED, cv::LINE_AA);
    }
}

} // namespace

cv::Mat renderPreview(const cv::Mat& frame, int width, const PreviewState& state)
{
    const double scale = static_cast<double>(width) / frame.cols;
    cv::Mat image;
    cv::resize(frame, image, {}, scale, scale, cv::INTER_AREA);

    if (state.landmarks)
        drawEyes(image, *state.landmarks, state.eyes, scale);
    drawText(image, statusText(state), 28, 0.7);
    drawText(image, helpText(state.winks), image.rows - kMargin, 0.5);
    return image;
}

} // namespace libero
