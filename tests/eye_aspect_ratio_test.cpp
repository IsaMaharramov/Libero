#include "core/eye_aspect_ratio.hpp"

#include <gtest/gtest.h>
#include <opencv2/core.hpp>

#include <array>

namespace libero
{
namespace
{

// Both eyes 10 px wide, with the lids of each eye `openings` px apart.
Landmarks faceWithEyeOpenings(PerEye<float> openings)
{
    Landmarks points(kLandmarkCount);
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
    {
        const float half = openings[eye] / 2;
        const std::array<cv::Point2f, kPointsPerEye> outline{
            {{0, 0}, {3, -half}, {7, -half}, {10, 0}, {7, half}, {3, half}}};
        for (std::size_t i = 0; i < kPointsPerEye; ++i)
            points[kEyeOutlines[eye][i]] = outline[i];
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
