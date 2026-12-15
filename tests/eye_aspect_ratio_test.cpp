#include "core/eye_aspect_ratio.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

namespace libero
{
namespace
{

// Both eyes 10 px wide, with the lids `opening` px apart.
Landmarks faceWithEyeOpening(float opening)
{
    Landmarks points(kLandmarkCount);
    for (const std::size_t begin : kEyeBegins)
    {
        cv::Point2f* eye = &points[begin];
        eye[0] = {0.0f, 0.0f};
        eye[1] = {3.0f, -opening / 2};
        eye[2] = {7.0f, -opening / 2};
        eye[3] = {10.0f, 0.0f};
        eye[4] = {7.0f, opening / 2};
        eye[5] = {3.0f, opening / 2};
    }
    return points;
}

TEST(EyeAspectRatioTest, MeasuresOpenEyes)
{
    EXPECT_NEAR(eyeAspectRatio(faceWithEyeOpening(4.0f)), 0.4, 1e-6);
}

TEST(EyeAspectRatioTest, IsZeroForClosedEyes)
{
    EXPECT_NEAR(eyeAspectRatio(faceWithEyeOpening(0.0f)), 0.0, 1e-6);
}

TEST(EyeAspectRatioTest, RejectsIncompleteLandmarks)
{
    EXPECT_THROW(eyeAspectRatio(Landmarks(5)), cv::Exception);
}

} // namespace
} // namespace libero
