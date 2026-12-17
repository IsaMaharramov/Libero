#include "core/lighting.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

namespace libero
{
namespace
{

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

} // namespace
} // namespace libero
