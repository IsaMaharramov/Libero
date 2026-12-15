#include "core/eye_aspect_ratio.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

namespace libero
{
namespace
{

// Both eyes 10 px wide, with the lids of each eye `openings` px apart.
Landmarks faceWithEyeOpenings(PerEye<float> openings)
{
    Landmarks points(kLandmarkCount);
    for (std::size_t i = 0; i < kEyeCount; ++i)
    {
        const float half = openings[i] / 2;
        cv::Point2f* eye = &points[kEyeBegins[i]];
        eye[0] = {0.0f, 0.0f};
        eye[1] = {3.0f, -half};
        eye[2] = {7.0f, -half};
        eye[3] = {10.0f, 0.0f};
        eye[4] = {7.0f, half};
        eye[5] = {3.0f, half};
    }
    return points;
}

TEST(EyeAspectRatioTest, MeasuresOpenEyes)
{
    const PerEye<double> ratios = eyeAspectRatios(faceWithEyeOpenings({4.0f, 4.0f}));
    EXPECT_NEAR(ratios[0], 0.4, 1e-6);
    EXPECT_NEAR(ratios[1], 0.4, 1e-6);
}

TEST(EyeAspectRatioTest, MeasuresEachEyeOnItsOwn)
{
    const PerEye<double> ratios = eyeAspectRatios(faceWithEyeOpenings({0.0f, 3.0f}));
    EXPECT_NEAR(ratios[0], 0.0, 1e-6);
    EXPECT_NEAR(ratios[1], 0.3, 1e-6);
}

TEST(EyeAspectRatioTest, RejectsIncompleteLandmarks)
{
    EXPECT_THROW(eyeAspectRatios(Landmarks(5)), cv::Exception);
}

} // namespace
} // namespace libero
