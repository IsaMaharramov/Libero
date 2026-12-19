#pragma once

#include "app/preview.hpp"
#include "app/text_font.hpp"
#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/settings_menu.hpp"

#include <opencv2/core.hpp>

#include <string>
#include <vector>

namespace libero
{

// Draws over a preview image that has `scale` pixels per logical pixel, so the
// text keeps its size on every screen and stays sharp.
class Painter
{
  public:
    Painter(cv::Mat& image, double scale, const TextFont& font) : image_(image), scale_(scale), font_(font) {}

    // The status goes at the top and the help at the bottom, which it shares with
    // the frame rate in the right corner, away from the eyes. A long help, such as
    // a settings error, wraps upward. A frame rate of 0 is left out.
    void drawText(const PreviewText& text, double fps);

    // The compact preview: the status and a light for each eye on the first line,
    // the help on the second, each shrunk to fit. Without `eyes` there are no lights.
    void drawStrip(const PreviewText& text, const EyePair* eyes);

    // Each eye's outline turns amber while that eye counts as closed.
    void drawEyes(const Landmarks& landmarks, const EyePair& eyes, double frameScale);

    // A bar for each eye at the right edge, in the order the eyes appear, filled
    // to how open the eye is. Marks show the close and open ratios, and the fill
    // turns amber while the eye counts as closed.
    void drawOpenness(const EyePair& eyes);

    // The settings with their values, as many as fit around the selected one,
    // which is amber. The keys to use, or why the settings cannot be saved, go at
    // the bottom.
    void drawMenu(const SettingsMenu& menu);

  private:
    // Pixels for a size in logical pixels, at least one.
    int px(double logical) const;
    int lineWidth(const std::string& line, double size) const;
    // Splits `text` into lines that fit `maxWidth` pixels. Lines break after a
    // comma where they can, which keeps a count with its command in "2 down,
    // 3 up", and else between words. A word too long for a line of its own is
    // shrunk when drawn.
    std::vector<std::string> wrap(const std::string& text, double size, int maxWidth) const;
    // Small text wrapped to `maxWidth` pixels, from the bottom margin upward.
    // Returns the baseline for a line above it.
    int drawFooter(const std::string& text, int maxWidth, const cv::Scalar& color);
    // Text with a dark outline, shrunk if needed to fit `maxWidth` pixels.
    void drawLine(const std::string& line, cv::Point origin, double size, int maxWidth,
                  const cv::Scalar& color);

    cv::Mat& image_;
    double scale_;
    const TextFont& font_;
};

} // namespace libero
