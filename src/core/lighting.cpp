#include "core/lighting.hpp"

#include <opencv2/core.hpp>

#include <algorithm>

namespace libero
{
namespace
{

// Webcams set their exposure to keep the image near mid-grey, about 120. An image
// or a face far darker than that means too little light for the camera.
constexpr double kDark = 50;
// A face that dark in an image twice as bright has the light behind it.
constexpr double kDimFace = 80;
constexpr double kBacklightContrast = 2.0;
// Without a face, a fifth of the image blown out to white is a bright window or
// lamp in view, which makes the camera darken everything else.
constexpr int kWhite = 245;
constexpr double kGlareShare = 0.2;

// A well lit face spreads its grey levels by 50 or more. Dim, flat or backlit
// light leaves it far less, and light from one side darkens one half.
constexpr double kFlatFace = 40;
constexpr double kUnevenSides = 0.6;

double meanOf(const cv::Mat& image)
{
    const cv::Scalar mean = cv::mean(image);
    return image.channels() == 1 ? mean[0] : (mean[0] + mean[1] + mean[2]) / 3;
}

} // namespace

Lighting measureLighting(const cv::Mat& image, const std::optional<cv::Rect>& face)
{
    Lighting lighting{.image = meanOf(image)};
    if (face)
    {
        const cv::Rect inside = *face & cv::Rect({}, image.size());
        if (!inside.empty())
            lighting.face = meanOf(image(inside));
    }
    cv::Mat white;
    cv::inRange(image, cv::Scalar::all(kWhite), cv::Scalar::all(255), white);
    lighting.glare = static_cast<double>(cv::countNonZero(white)) / static_cast<double>(image.total());
    return lighting;
}

LightProblem lightProblem(const Lighting& lighting)
{
    if (!lighting.face)
    {
        if (lighting.image < kDark)
            return LightProblem::Dark;
        return lighting.glare > kGlareShare ? LightProblem::Backlight : LightProblem::None;
    }
    if (*lighting.face < kDimFace && lighting.image > *lighting.face * kBacklightContrast)
        return LightProblem::Backlight;
    return *lighting.face < kDark ? LightProblem::Dark : LightProblem::None;
}

bool poorlyLit(const cv::Mat& face)
{
    if (face.cols < 2)
        return false;
    cv::Scalar mean;
    cv::Scalar spread;
    cv::meanStdDev(face, mean, spread);
    const int half = face.cols / 2;
    const double left = cv::mean(face.colRange(0, half))[0];
    const double right = cv::mean(face.colRange(half, face.cols))[0];
    return spread[0] < kFlatFace || std::min(left, right) < std::max(left, right) * kUnevenSides;
}

} // namespace libero
