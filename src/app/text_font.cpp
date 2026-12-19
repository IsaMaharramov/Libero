#include "app/text_font.hpp"

#include <opencv2/imgproc.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace libero
{
namespace
{

constexpr char32_t kReplacement = 0xFFFD;

// The letters of UTF-8 text. A broken sequence reads as the replacement mark.
std::vector<char32_t> lettersOf(std::string_view text)
{
    std::vector<char32_t> letters;
    for (std::size_t at = 0; at < text.size();)
    {
        const auto lead = static_cast<unsigned char>(text[at++]);
        const int more = lead < 0x80 ? 0 : lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : -1;
        if (more < 0)
        {
            letters.push_back(kReplacement);
            continue;
        }
        char32_t letter = more == 0 ? lead : lead & (0x3F >> more);
        for (int i = 0; i < more; ++i, ++at)
        {
            if (at >= text.size() || (static_cast<unsigned char>(text[at]) & 0xC0) != 0x80)
            {
                letter = kReplacement;
                break;
            }
            letter = (letter << 6) | (static_cast<unsigned char>(text[at]) & 0x3F);
        }
        letters.push_back(letter);
    }
    return letters;
}

// Lays `color` over `image` as much as `alpha` covers each pixel.
void blend(cv::Mat image, const cv::Mat& alpha, const cv::Scalar& color)
{
    for (int y = 0; y < image.rows; ++y)
    {
        auto* pixel = image.ptr<cv::Vec3b>(y);
        const auto* cover = alpha.ptr<unsigned char>(y);
        for (int x = 0; x < image.cols; ++x)
        {
            for (int channel = 0; channel < 3; ++channel)
            {
                const double mixed =
                    pixel[x][channel] + (color[channel] - pixel[x][channel]) * cover[x] / 255.0;
                pixel[x][channel] = cv::saturate_cast<unsigned char>(mixed);
            }
        }
    }
}

} // namespace

TextFont::TextFont(const std::filesystem::path& file)
{
    if (FT_Init_FreeType(&library_) != 0)
        throw std::runtime_error("Cannot start FreeType to draw text");
    if (FT_New_Face(library_, file.string().c_str(), 0, &face_) != 0)
    {
        FT_Done_FreeType(library_);
        throw std::runtime_error("Cannot read the font " + file.string());
    }
}

TextFont::~TextFont()
{
    FT_Done_Face(face_);
    FT_Done_FreeType(library_);
}

int TextFont::width(std::string_view text, int size) const
{
    int width = 0;
    for (const char32_t letter : lettersOf(text))
        width += glyph(letter, size).advance;
    return width;
}

void TextFont::draw(cv::Mat& image, std::string_view text, cv::Point origin, int size,
                    const cv::Scalar& color, int outline) const
{
    // The letters' coverage in a box from above the tallest to below the lowest,
    // with room around them for the outline.
    const int above = size + outline;
    const int below = size / 2 + outline;
    cv::Mat letters = cv::Mat::zeros(above + below, width(text, size) + 2 * outline, CV_8U);
    int pen = outline;
    for (const char32_t letter : lettersOf(text))
    {
        const Glyph& shape = glyph(letter, size);
        const cv::Rect place = cv::Rect(cv::Point(pen, above) + shape.offset, shape.coverage.size()) &
                               cv::Rect({}, letters.size());
        if (!place.empty())
        {
            // Neighbouring letters can overlap a little, so the fuller coverage stays.
            cv::Mat target = letters(place);
            cv::max(target, shape.coverage(place - (cv::Point(pen, above) + shape.offset)), target);
        }
        pen += shape.advance;
    }

    cv::Mat edge;
    const int reach = 2 * outline + 1;
    cv::dilate(letters, edge, cv::getStructuringElement(cv::MORPH_ELLIPSE, {reach, reach}));

    const cv::Rect box(origin - cv::Point(outline, above), letters.size());
    const cv::Rect shown = box & cv::Rect({}, image.size());
    if (shown.empty())
        return;
    const cv::Rect inside = shown - box.tl();
    blend(image(shown), edge(inside), {0, 0, 0});
    blend(image(shown), letters(inside), color);
}

const TextFont::Glyph& TextFont::glyph(char32_t letter, int size) const
{
    const auto key = std::pair(size, letter);
    if (const auto known = glyphs_.find(key); known != glyphs_.end())
        return known->second;

    Glyph shape;
    FT_Set_Pixel_Sizes(face_, 0, static_cast<FT_UInt>(size));
    if (FT_Load_Char(face_, letter, FT_LOAD_RENDER) == 0)
    {
        const FT_GlyphSlot slot = face_->glyph;
        const FT_Bitmap& bitmap = slot->bitmap;
        const cv::Mat rows(static_cast<int>(bitmap.rows), static_cast<int>(bitmap.width), CV_8U,
                           bitmap.buffer, static_cast<std::size_t>(bitmap.pitch));
        shape.coverage = rows.clone();
        shape.offset = {slot->bitmap_left, -slot->bitmap_top};
        shape.advance = static_cast<int>(slot->advance.x >> 6);
    }
    return glyphs_.emplace(key, std::move(shape)).first->second;
}

} // namespace libero
