#include "core/eye_aspect_ratio.hpp"

#include <opencv2/core.hpp>

namespace libero
{
namespace
{

// p(0) and p(3) are the corners, p(1) and p(2) lie on the upper lid, and p(4)
// and p(5) on the lower lid, below p(2) and p(1).
double singleEye(const Landmarks& landmarks, const EyeOutline& outline)
{
    const auto p = [&](std::size_t i) { return landmarks[outline[i]]; };
    const double height = cv::norm(p(1) - p(5)) + cv::norm(p(2) - p(4));
    const double width = cv::norm(p(0) - p(3));
    return width > 0.0 ? height / (2.0 * width) : 0.0;
}

} // namespace

PerEye<double> eyeAspectRatios(const Landmarks& landmarks)
{
    CV_Assert(landmarks.size() == kLandmarkCount);
    return {singleEye(landmarks, kEyeOutlines[0]), singleEye(landmarks, kEyeOutlines[1])};
}

} // namespace libero
