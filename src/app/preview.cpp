#include "app/preview.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace libero
{
namespace
{

constexpr int kMargin = 10;
constexpr int kFont = cv::FONT_HERSHEY_SIMPLEX;
constexpr double kLargeText = 0.7;
constexpr double kSmallText = 0.5;
const cv::Scalar kWhite{255, 255, 255};
const cv::Scalar kBlack{0, 0, 0};
const cv::Scalar kGreen{90, 210, 90};
const cv::Scalar kAmber{0, 190, 255};
const cv::Scalar kBackground{40, 40, 40};

// Below this rate a quick wink can fall between frames and be missed.
constexpr long kLowFrameRate = 15;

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

std::string doneText(Command command, bool paused)
{
    switch (command)
    {
    case Command::ScrollDown:
        return "Scrolled down";
    case Command::ScrollUp:
        return "Scrolled up";
    case Command::TogglePause:
        return paused ? "Paused" : "Resumed";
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
    {
        if (std::string done = doneText(state.lastCommand, winks.paused()); !done.empty())
            return done;
        return winks.paused() ? "Paused" : "Ready";
    }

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

int textWidth(const std::string& text, double scale)
{
    int baseline = 0;
    return cv::getTextSize(text, kFont, scale, 2, &baseline).width;
}

// Text with a dark outline, shrunk if needed to fit `maxWidth` pixels.
void drawText(cv::Mat& image, const std::string& text, cv::Point origin, double scale, int maxWidth,
              const cv::Scalar& color = kWhite)
{
    scale *= std::min(1.0, static_cast<double>(maxWidth) / textWidth(text, scale));
    cv::putText(image, text, origin, kFont, scale, kBlack, 4, cv::LINE_AA);
    cv::putText(image, text, origin, kFont, scale, color, 2, cv::LINE_AA);
}

void drawStatusLine(cv::Mat& image, const std::string& status)
{
    drawText(image, status, {kMargin, 28}, kLargeText, image.cols - 2 * kMargin);
}

// The help text shares the bottom line with the frame rate in the right corner,
// away from the eyes.
void drawBottomLine(cv::Mat& image, const std::string& help, double fps)
{
    const int y = image.rows - kMargin;
    int helpWidth = image.cols - 2 * kMargin;
    if (const long shown = std::lround(fps); shown > 0)
    {
        const std::string rate = std::to_string(shown) + " fps";
        const int width = textWidth(rate, kSmallText);
        drawText(image, rate, {image.cols - kMargin - width, y}, kSmallText, width,
                 shown < kLowFrameRate ? kAmber : kWhite);
        helpWidth -= width + kMargin;
    }
    drawText(image, help, {kMargin, y}, kSmallText, helpWidth);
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
    drawStatusLine(image, statusText(state));
    drawBottomLine(image, helpText(state.winks), state.fps);
    return image;
}

cv::Mat renderMessage(cv::Size size, const std::string& status, const std::string& help)
{
    cv::Mat image(size, CV_8UC3, kBackground);
    drawStatusLine(image, status);
    drawBottomLine(image, help, 0.0);
    return image;
}

} // namespace libero
