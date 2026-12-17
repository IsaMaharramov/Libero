#include "core/lighting.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

namespace libero
{
namespace
{

// A face as a patch of light and dark stripes, which spread its grey levels the
// way the features of a face do.
cv::Mat face(int dark, int light)
{
    cv::Mat image(60, 60, CV_8UC1);
    for (int row = 0; row < image.rows; ++row)
        image.row(row).setTo(row / 6 % 2 == 0 ? dark : light);
    return image;
}

TEST(LightingTest, MeasuresTheImageTheFaceAndTheGlare)
{
    cv::Mat image(100, 100, CV_8UC3, cv::Scalar::all(100));
    image(cv::Rect(0, 0, 100, 25)).setTo(cv::Scalar::all(255));
    image(cv::Rect(40, 40, 20, 20)).setTo(cv::Scalar::all(30));

    const Lighting lighting = measureLighting(image, cv::Rect(40, 40, 20, 20));
    ASSERT_TRUE(lighting.face);
    EXPECT_DOUBLE_EQ(*lighting.face, 30);
    EXPECT_DOUBLE_EQ(lighting.glare, 0.25);
    EXPECT_NEAR(lighting.image, (25 * 255 + 71 * 100 + 4 * 30) / 100.0, 1e-9);
}

TEST(LightingTest, AFaceHalfOutsideTheImageIsMeasuredWhereItShows)
{
    const cv::Mat image(100, 100, CV_8UC3, cv::Scalar::all(80));
    EXPECT_DOUBLE_EQ(*measureLighting(image, cv::Rect(80, 80, 40, 40)).face, 80);
    EXPECT_FALSE(measureLighting(image, cv::Rect(200, 200, 40, 40)).face);
}

TEST(LightingTest, NamesTheProblem)
{
    EXPECT_EQ(lightProblem({.image = 120, .face = 110}), LightProblem::None);
    EXPECT_EQ(lightProblem({.image = 30, .face = 35}), LightProblem::Dark);
    EXPECT_EQ(lightProblem({.image = 180, .face = 40}), LightProblem::Backlight);
    EXPECT_EQ(lightProblem({.image = 30}), LightProblem::Dark);
    EXPECT_EQ(lightProblem({.image = 140, .glare = 0.3}), LightProblem::Backlight);
    EXPECT_EQ(lightProblem({.image = 140, .glare = 0.05}), LightProblem::None);
}

TEST(LightingTest, AWellLitFaceIsLeftAsItIs)
{
    EXPECT_FALSE(poorlyLit(face(60, 200)));
}

TEST(LightingTest, DimFlatAndSideLitFacesAreEvenedOut)
{
    EXPECT_TRUE(poorlyLit(face(15, 45)));
    EXPECT_TRUE(poorlyLit(face(100, 150)));

    cv::Mat sideLit = face(60, 200);
    sideLit.colRange(0, 30) /= 4;
    EXPECT_TRUE(poorlyLit(sideLit));
}

} // namespace
} // namespace libero
