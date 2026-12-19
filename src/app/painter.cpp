#include "app/painter.hpp"

#include "core/language.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <sstream>

namespace libero
{
namespace
{

const cv::Scalar kWhite{255, 255, 255};
const cv::Scalar kBlack{0, 0, 0};
const cv::Scalar kGreen{90, 210, 90};
const cv::Scalar kAmber{0, 190, 255};

// Sizes in logical pixels, which a screen set above 100% draws with more pixels.
constexpr double kMargin = 10;
constexpr double kStatusBaseline = 28;
constexpr double kLargeText = 20;
constexpr double kSmallText = 14;
constexpr double kSmallLineHeight = 20;
// From the menu's title to its first row.
constexpr double kMenuTop = 26;
constexpr double kOutline = 1.5;
constexpr double kEyeDotRadius = 2;
constexpr double kEyeLightRadius = 6;
constexpr double kStripStatusBaseline = 26;
constexpr double kMeterWidth = 8;
constexpr double kMeterGap = 6;
constexpr double kMeterTop = 44;
constexpr double kMarkOverhang = 3;
// A share of the image height, so the meters fit any preview size.
constexpr double kMeterHeight = 0.3;
// The top of a meter stands for this share of the eye's open value.
constexpr double kMeterRange = 1.25;

// Below this rate a quick wink can fall between frames and be missed.
constexpr long kLowFrameRate = 15;

std::vector<std::string> wordsOf(const std::string& text)
{
    std::istringstream stream(text);
    std::vector<std::string> words;
    for (std::string word; stream >> word;)
        words.push_back(word);
    return words;
}

// The text cut after each comma: "2 down, 3 up" gives "2 down," and "3 up".
std::vector<std::string> phrasesOf(const std::string& text)
{
    std::vector<std::string> phrases;
    bool open = false; // whether the last phrase goes on
    for (const std::string& word : wordsOf(text))
    {
        if (open)
            phrases.back() += ' ' + word;
        else
            phrases.push_back(word);
        open = !word.ends_with(',');
    }
    return phrases;
}

} // namespace

void Painter::drawText(const PreviewText& text, double fps)
{
    const int margin = px(kMargin);
    drawLine(text.status, {margin, px(kStatusBaseline)}, kLargeText, image_.cols - 2 * margin, kWhite);

    int helpWidth = image_.cols - 2 * margin;
    if (const long shown = std::lround(fps); shown > 0)
    {
        const std::string rate = std::to_string(shown) + " fps";
        const int width = lineWidth(rate, kSmallText);
        drawLine(rate, {image_.cols - margin - width, image_.rows - margin}, kSmallText, width,
                 shown < kLowFrameRate ? kAmber : kWhite);
        helpWidth -= width + margin;
    }
    drawFooter(text.help, helpWidth, kWhite);
}

void Painter::drawStrip(const PreviewText& text, const EyePair* eyes)
{
    const int margin = px(kMargin);
    int statusWidth = image_.cols - 2 * margin;
    if (eyes)
    {
        const int radius = px(kEyeLightRadius);
        const int y = px(kStripStatusBaseline) - radius;
        int x = image_.cols - margin - static_cast<int>(kEyeCount) * 3 * radius + radius;
        for (std::size_t eye = 0; eye < kEyeCount; ++eye, x += 3 * radius)
            cv::circle(image_, {x, y}, radius, eyes->closed(eye) ? kAmber : kGreen, cv::FILLED, cv::LINE_AA);
        statusWidth -= static_cast<int>(kEyeCount) * 3 * radius;
    }
    drawLine(text.status, {margin, px(kStripStatusBaseline)}, kLargeText, statusWidth, kWhite);
    drawLine(text.help, {margin, image_.rows - margin}, kSmallText, image_.cols - 2 * margin, kWhite);
}

void Painter::drawEyes(const Landmarks& landmarks, const EyePair& eyes, double frameScale)
{
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
    {
        const cv::Scalar color = eyes.closed(eye) ? kAmber : kGreen;
        for (const std::size_t point : kEyeOutlines[eye])
            cv::circle(image_, landmarks[point] * frameScale, px(kEyeDotRadius), color, cv::FILLED,
                       cv::LINE_AA);
    }
}

void Painter::drawOpenness(const EyePair& eyes)
{
    const int width = px(kMeterWidth);
    const int gap = px(kMeterGap);
    const int top = px(kMeterTop);
    const int height = std::max(1, cvRound(image_.rows * kMeterHeight));
    const auto levelOf = [&](double share) {
        return top + height - cvRound(height * std::clamp(share / kMeterRange, 0.0, 1.0));
    };

    int left = image_.cols - px(kMargin) - static_cast<int>(kEyeCount) * (width + gap) + gap;
    for (std::size_t eye = 0; eye < kEyeCount; ++eye, left += width + gap)
    {
        cv::rectangle(image_, cv::Rect(left, top, width, height), kBlack, cv::FILLED);
        const int level = levelOf(eyes.openness(eye));
        cv::rectangle(image_, cv::Rect(left, level, width, top + height - level),
                      eyes.closed(eye) ? kAmber : kGreen, cv::FILLED);
        for (const double ratio : {eyes.thresholds().closeRatio, eyes.thresholds().openRatio})
        {
            const int y = levelOf(ratio);
            cv::line(image_, {left - px(kMarkOverhang), y}, {left + width + px(kMarkOverhang), y}, kWhite,
                     px(1));
        }
    }
}

void Painter::drawMenu(const SettingsMenu& menu)
{
    const int margin = px(kMargin);
    const int width = image_.cols - 2 * margin;
    const int lineHeight = px(kSmallLineHeight);
    drawLine(tr("Settings"), {margin, px(kStatusBaseline)}, kLargeText, width, kWhite);

    const bool broken = !menu.error().empty();
    const int bottom = drawFooter(broken ? menu.error() : tr("Arrows change, Enter saves, Esc cancels"),
                                  width, broken ? kAmber : kWhite);

    const std::vector<SettingsMenu::Row> rows = menu.rows();
    const int count = static_cast<int>(rows.size());
    const int selected = static_cast<int>(menu.selected());
    const int top = px(kStatusBaseline) + px(kMenuTop);
    const int shown = std::clamp((bottom - top) / lineHeight, 1, count);
    const int first = std::clamp(selected - shown / 2, 0, count - shown);
    for (int row = first; row < first + shown; ++row)
    {
        const int baseline = top + (row - first) * lineHeight;
        const cv::Scalar& color = row == selected ? kAmber : kWhite;
        const auto& [label, value] = rows[static_cast<std::size_t>(row)];
        const int valueWidth = lineWidth(value, kSmallText);
        drawLine(label, {margin, baseline}, kSmallText, width - valueWidth - margin, color);
        if (!value.empty())
            drawLine(value, {image_.cols - margin - valueWidth, baseline}, kSmallText, valueWidth, color);
    }
}

int Painter::px(double logical) const
{
    return std::max(1, cvRound(logical * scale_));
}

int Painter::lineWidth(const std::string& line, double size) const
{
    return font_.width(line, px(size));
}

std::vector<std::string> Painter::wrap(const std::string& text, double size, int maxWidth) const
{
    std::vector<std::string> lines;
    const auto fits = [&](const std::string& line) { return lineWidth(line, size) <= maxWidth; };
    const auto add = [&](const std::string& piece) {
        if (!lines.empty() && fits(lines.back() + ' ' + piece))
            lines.back() += ' ' + piece;
        else
            lines.push_back(piece);
    };
    for (const std::string& phrase : phrasesOf(text))
    {
        if (fits(phrase))
            add(phrase);
        else
            std::ranges::for_each(wordsOf(phrase), add);
    }
    return lines;
}

int Painter::drawFooter(const std::string& text, int maxWidth, const cv::Scalar& color)
{
    const int margin = px(kMargin);
    int y = image_.rows - margin;
    const std::vector<std::string> lines = wrap(text, kSmallText, maxWidth);
    for (auto line = lines.rbegin(); line != lines.rend(); ++line, y -= px(kSmallLineHeight))
        drawLine(*line, {margin, y}, kSmallText, maxWidth, color);
    return y;
}

void Painter::drawLine(const std::string& line, cv::Point origin, double size, int maxWidth,
                       const cv::Scalar& color)
{
    const double fit = std::min(1.0, static_cast<double>(maxWidth) / std::max(1, lineWidth(line, size)));
    font_.draw(image_, line, origin, px(size * fit), color, px(kOutline));
}

} // namespace libero
