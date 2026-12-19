#pragma once

#include <opencv2/core.hpp>

#include <filesystem>
#include <map>
#include <string_view>
#include <utility>

// FreeType's handles, as its headers declare them.
struct FT_LibraryRec_;
struct FT_FaceRec_;

namespace libero
{

// A TrueType font that draws UTF-8 text onto BGR images, in every script it has
// letters for. Sizes are in pixels.
class TextFont
{
  public:
    // Throws if the file is not a font FreeType reads.
    explicit TextFont(const std::filesystem::path& file);
    ~TextFont();
    TextFont(const TextFont&) = delete;
    TextFont& operator=(const TextFont&) = delete;

    // How far `text` reaches at `size`.
    int width(std::string_view text, int size) const;

    // Draws `text` from `origin` on its baseline, with a black outline `outline`
    // pixels wide that keeps it readable on any camera image.
    void draw(cv::Mat& image, std::string_view text, cv::Point origin, int size, const cv::Scalar& color,
              int outline) const;

  private:
    struct Glyph
    {
        cv::Mat coverage; // 0 to 255
        cv::Point offset; // of the coverage's top left from the pen on the baseline
        int advance = 0;
    };

    const Glyph& glyph(char32_t letter, int size) const;

    FT_LibraryRec_* library_ = nullptr;
    FT_FaceRec_* face_ = nullptr;
    // The preview draws the same few letters at a few sizes, frame after frame.
    mutable std::map<std::pair<int, char32_t>, Glyph> glyphs_;
};

} // namespace libero
