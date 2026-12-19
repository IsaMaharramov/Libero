#include "app/text_font.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

namespace libero
{
namespace
{

class TextFontTest : public ::testing::Test
{
  protected:
    // How many pixels the text changed on a grey image.
    int drawnPixels(std::string_view text)
    {
        cv::Mat image(40, 300, CV_8UC3, cv::Scalar(90, 90, 90));
        font_.draw(image, text, {5, 28}, 20, {255, 255, 255}, 2);
        cv::Mat changed;
        cv::compare(image.reshape(1), 90, changed, cv::CMP_NE);
        return cv::countNonZero(changed);
    }

    TextFont font_{LIBERO_FONT_FILE};
};

TEST_F(TextFontTest, MeasuresWiderTextWider)
{
    EXPECT_EQ(font_.width("", 20), 0);
    EXPECT_GT(font_.width("Scrolled down", 20), font_.width("Scrolled", 20));
    EXPECT_GT(font_.width("Ready", 28), font_.width("Ready", 14));
}

// Every letter the translations use has a shape in the font.
TEST_F(TextFontTest, DrawsEveryScriptOfTheTranslations)
{
    for (const char* text : {"Ready", "Hazırdır: ə ğ ş ı İ", "Ç ö ü", "Готово", "Défilé à l'œil"})
        EXPECT_GT(drawnPixels(text), 100) << text;
}

TEST_F(TextFontTest, ClipsTextAtTheEdges)
{
    cv::Mat image(10, 10, CV_8UC3, cv::Scalar(90, 90, 90));
    font_.draw(image, "Clipped", {-30, 5}, 20, {255, 255, 255}, 2);
    font_.draw(image, "Gone", {500, 500}, 20, {255, 255, 255}, 2);
    EXPECT_EQ(image.size(), cv::Size(10, 10));
}

TEST_F(TextFontTest, MarksBrokenText)
{
    EXPECT_GT(font_.width("\xC3", 20), 0);
    EXPECT_GT(drawnPixels("\xFF\xC3("), 100);
}

TEST(TextFontFileTest, RejectsAFileThatIsNoFont)
{
    EXPECT_THROW(TextFont(LIBERO_SETTINGS_FILE), std::runtime_error);
}

} // namespace
} // namespace libero
