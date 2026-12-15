#include "core/eye_aspect_ratio.hpp"

#include <opencv2/core.hpp>

namespace libero
{
namespace
{

// p[0] and p[3] are the corners, p[1] and p[2] the upper lid, p[4] and p[5] the lower lid.
double singleEye(const cv::Point2f* p)
{
    const double height = cv::norm(p[1] - p[5]) + cv::norm(p[2] - p[4]);
    const double width = cv::norm(p[0] - p[3]);
    return width > 0.0 ? height / (2.0 * width) : 0.0;
}

} // namespace

double eyeAspectRatio(const Landmarks& landmarks)
{
    CV_Assert(landmarks.size() == kLandmarkCount);

    double sum = 0.0;
    for (const std::size_t begin : kEyeBegins)
        sum += singleEye(&landmarks[begin]);
    return sum / static_cast<double>(kEyeBegins.size());
}

} // namespace libero
