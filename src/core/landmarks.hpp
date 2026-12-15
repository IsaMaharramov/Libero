#pragma once

#include <opencv2/core/types.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace libero
{

// 68 facial landmarks in the iBUG 300-W layout.
using Landmarks = std::vector<cv::Point2f>;

inline constexpr std::size_t kLandmarkCount = 68;
inline constexpr std::size_t kEyeCount = 2;

template <typename T> using PerEye = std::array<T, kEyeCount>;

// Each eye is outlined by six consecutive points: 36-41 and 42-47.
inline constexpr std::size_t kPointsPerEye = 6;
inline constexpr PerEye<std::size_t> kEyeBegins{36, 42};

} // namespace libero
