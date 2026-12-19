#include "app/preview.hpp"

#include "app/painter.hpp"
#include "app/preview_text.hpp"
#include "core/lighting.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <optional>

namespace libero
{
namespace
{

const cv::Scalar kBackground{40, 40, 40};

// Where the face is in the preview image: the box around its landmarks. OpenCV 5
// moved cv::boundingRect out of imgproc, so it is worked out here.
std::optional<cv::Rect> faceArea(const std::optional<Landmarks>& landmarks, double frameScale)
{
    if (!landmarks)
        return std::nullopt;
    const auto [left, right] = std::ranges::minmax(*landmarks, {}, &cv::Point2f::x);
    const auto [top, bottom] = std::ranges::minmax(*landmarks, {}, &cv::Point2f::y);
    return cv::Rect(cv::Point(cvRound(left.x * frameScale), cvRound(top.y * frameScale)),
                    cv::Point(cvRound(right.x * frameScale), cvRound(bottom.y * frameScale)));
}

cv::Mat blank(cv::Size size, double scale)
{
    return {cvRound(size.height * scale), cvRound(size.width * scale), CV_8UC3, kBackground};
}

void makeGrey(cv::Mat& image)
{
    cv::Mat grey;
    cv::cvtColor(image, grey, cv::COLOR_BGR2GRAY);
    cv::cvtColor(grey, image, cv::COLOR_GRAY2BGR);
}

} // namespace

cv::Mat renderPreview(const cv::Mat& frame, int width, double scale, const TextFont& font,
                      const PreviewState& state)
{
    const double frameScale = width * scale / frame.cols;
    cv::Mat image;
    cv::resize(frame, image, {}, frameScale, frameScale, cv::INTER_AREA);
    const PreviewText text = describe(state, measureLighting(image, faceArea(state.landmarks, frameScale)));
    if (state.compact)
    {
        cv::Mat strip = blank({width, kCompactPreviewHeight}, scale);
        const bool seen = state.landmarks && state.eyes.calibrated();
        Painter(strip, scale, font).drawStrip(text, seen ? &state.eyes : nullptr);
        return strip;
    }
    // A grey image shows at a glance that scrolling is paused.
    if (state.winks.paused())
        makeGrey(image);

    Painter painter(image, scale, font);
    if (state.landmarks)
    {
        painter.drawEyes(*state.landmarks, state.eyes, frameScale);
        if (state.showEyeOpenness && state.eyes.calibrated())
            painter.drawOpenness(state.eyes);
    }
    painter.drawText(text, state.fps);
    return image;
}

cv::Mat renderMessage(cv::Size size, double scale, const TextFont& font, const PreviewText& text,
                      bool compact)
{
    cv::Mat image = blank(size, scale);
    Painter painter(image, scale, font);
    if (compact)
        painter.drawStrip(text, nullptr);
    else
        painter.drawText(text, 0.0);
    return image;
}

cv::Mat renderMenu(cv::Size size, double scale, const TextFont& font, const SettingsMenu& menu)
{
    cv::Mat image = blank(size, scale);
    Painter(image, scale, font).drawMenu(menu);
    return image;
}

} // namespace libero
