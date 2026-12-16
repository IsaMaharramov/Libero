#include "app/preview.hpp"

#include "app/painter.hpp"
#include "app/preview_text.hpp"

#include <opencv2/imgproc.hpp>

namespace libero
{
namespace
{

const cv::Scalar kBackground{40, 40, 40};

double brightness(const cv::Mat& image)
{
    const cv::Scalar mean = cv::mean(image);
    return (mean[0] + mean[1] + mean[2]) / 3;
}

void makeGrey(cv::Mat& image)
{
    cv::Mat grey;
    cv::cvtColor(image, grey, cv::COLOR_BGR2GRAY);
    cv::cvtColor(grey, image, cv::COLOR_GRAY2BGR);
}

} // namespace

cv::Mat renderPreview(const cv::Mat& frame, int width, double scale, const PreviewState& state)
{
    const double frameScale = width * scale / frame.cols;
    cv::Mat image;
    cv::resize(frame, image, {}, frameScale, frameScale, cv::INTER_AREA);
    const PreviewText text = describe(state, brightness(image));
    // A grey image shows at a glance that scrolling is paused.
    if (state.winks.paused())
        makeGrey(image);

    Painter painter(image, scale);
    if (state.landmarks)
    {
        painter.drawEyes(*state.landmarks, state.eyes, frameScale);
        if (state.showEyeOpenness && state.eyes.calibrated())
            painter.drawOpenness(state.eyes);
    }
    painter.drawText(text, state.fps);
    return image;
}

cv::Mat renderMessage(cv::Size size, double scale, const PreviewText& text)
{
    cv::Mat image(cvRound(size.height * scale), cvRound(size.width * scale), CV_8UC3, kBackground);
    Painter(image, scale).drawText(text, 0.0);
    return image;
}

} // namespace libero
