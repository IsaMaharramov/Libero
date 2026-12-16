#include "app/preview.hpp"

#include "app/preview_text.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace libero
{
namespace
{

constexpr int kFont = cv::FONT_HERSHEY_SIMPLEX;
const cv::Scalar kWhite{255, 255, 255};
const cv::Scalar kBlack{0, 0, 0};
const cv::Scalar kGreen{90, 210, 90};
const cv::Scalar kAmber{0, 190, 255};
const cv::Scalar kBackground{40, 40, 40};

// Sizes in logical pixels, which a screen set above 100% draws with more pixels.
constexpr double kMargin = 10;
constexpr double kStatusBaseline = 28;
constexpr double kLargeText = 0.7; // font scale
constexpr double kSmallText = 0.5;
constexpr double kSmallLineHeight = 20;
constexpr double kStroke = 2;
constexpr double kEyeDotRadius = 2;

// Below this rate a quick wink can fall between frames and be missed.
constexpr long kLowFrameRate = 15;

double brightness(const cv::Mat& image)
{
    const cv::Scalar mean = cv::mean(image);
    return (mean[0] + mean[1] + mean[2]) / 3;
}

// Draws over a preview image that has `scale` pixels per logical pixel, so the
// text keeps its size on every screen and stays sharp.
class Painter
{
  public:
    Painter(cv::Mat& image, double scale) : image_(image), scale_(scale) {}

    // The status goes at the top and the help at the bottom, which it shares with
    // the frame rate in the right corner, away from the eyes. A long help, such as
    // a settings error, wraps upward.
    void drawText(const PreviewText& text, double fps)
    {
        const int margin = px(kMargin);
        drawLine(text.status, {margin, px(kStatusBaseline)}, kLargeText, image_.cols - 2 * margin);

        int y = image_.rows - margin;
        int helpWidth = image_.cols - 2 * margin;
        if (const long shown = std::lround(fps); shown > 0)
        {
            const std::string rate = std::to_string(shown) + " fps";
            const int width = lineWidth(rate, kSmallText);
            drawLine(rate, {image_.cols - margin - width, y}, kSmallText, width,
                     shown < kLowFrameRate ? kAmber : kWhite);
            helpWidth -= width + margin;
        }
        const std::vector<std::string> lines = wrap(text.help, kSmallText, helpWidth);
        for (auto line = lines.rbegin(); line != lines.rend(); ++line, y -= px(kSmallLineHeight))
            drawLine(*line, {margin, y}, kSmallText, helpWidth);
    }

    // Each eye's outline turns amber while that eye counts as closed.
    void drawEyes(const Landmarks& landmarks, const EyePair& eyes, double frameScale)
    {
        for (std::size_t eye = 0; eye < kEyeCount; ++eye)
        {
            const cv::Scalar color = eyes.closed(eye) ? kAmber : kGreen;
            for (std::size_t i = 0; i < kPointsPerEye; ++i)
                cv::circle(image_, landmarks[kEyeBegins[eye] + i] * frameScale, px(kEyeDotRadius), color,
                           cv::FILLED, cv::LINE_AA);
        }
    }

  private:
    int px(double logical) const { return std::max(1, cvRound(logical * scale_)); }

    int lineWidth(const std::string& line, double size) const
    {
        int baseline = 0;
        return cv::getTextSize(line, kFont, size * scale_, px(kStroke), &baseline).width;
    }

    // Splits `text` at spaces into lines that fit `maxWidth` pixels. A word too long
    // for a line of its own is shrunk when drawn.
    std::vector<std::string> wrap(const std::string& text, double size, int maxWidth) const
    {
        std::vector<std::string> lines;
        std::istringstream words(text);
        for (std::string word; words >> word;)
        {
            if (!lines.empty() && lineWidth(lines.back() + ' ' + word, size) <= maxWidth)
                lines.back() += ' ' + word;
            else
                lines.push_back(word);
        }
        return lines;
    }

    // Text with a dark outline, shrunk if needed to fit `maxWidth` pixels.
    void drawLine(const std::string& line, cv::Point origin, double size, int maxWidth,
                  const cv::Scalar& color = kWhite)
    {
        const double fit = std::min(1.0, static_cast<double>(maxWidth) / lineWidth(line, size));
        const double fontScale = size * scale_ * fit;
        cv::putText(image_, line, origin, kFont, fontScale, kBlack, 2 * px(kStroke), cv::LINE_AA);
        cv::putText(image_, line, origin, kFont, fontScale, color, px(kStroke), cv::LINE_AA);
    }

    cv::Mat& image_;
    double scale_;
};

} // namespace

cv::Mat renderPreview(const cv::Mat& frame, int width, double scale, const PreviewState& state)
{
    const double frameScale = width * scale / frame.cols;
    cv::Mat image;
    cv::resize(frame, image, {}, frameScale, frameScale, cv::INTER_AREA);
    const PreviewText text = describe(state, brightness(image));

    Painter painter(image, scale);
    if (state.landmarks)
        painter.drawEyes(*state.landmarks, state.eyes, frameScale);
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
