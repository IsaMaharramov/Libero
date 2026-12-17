#pragma once

#include <opencv2/core/types.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace libero
{

// The 478 points of MediaPipe's face mesh, in pixels of the camera frame.
using Landmarks = std::vector<cv::Point2f>;

inline constexpr std::size_t kLandmarkCount = 478;
inline constexpr std::size_t kEyeCount = 2;

template <typename T> using PerEye = std::array<T, kEyeCount>;

// Six points outline each eye: a corner, two points along the upper lid, the
// other corner, then the two points of the lower lid in the opposite direction.
// The first eye is the one on the left of the image.
inline constexpr std::size_t kPointsPerEye = 6;
using EyeOutline = std::array<std::size_t, kPointsPerEye>;
inline constexpr PerEye<EyeOutline> kEyeOutlines{{
    {33, 160, 158, 133, 153, 144},
    {362, 385, 387, 263, 373, 380},
}};

} // namespace libero
