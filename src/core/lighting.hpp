#pragma once

#include <opencv2/core.hpp>

#include <optional>

namespace libero
{

// How the camera image is lit, in grey levels from 0 to 255.
struct Lighting
{
    double image = 0;           // the mean of the whole image
    std::optional<double> face; // the mean of the face, while one is in view
    double glare = 0;           // the share of the image that is nearly white
};

// `face` is where the face is in the colour image `image`, while one is in view.
Lighting measureLighting(const cv::Mat& image, const std::optional<cv::Rect>& face);

enum class LightProblem
{
    None,
    // Too little light, so the camera sees mostly noise.
    Dark,
    // A bright light behind the user, such as a window, against which the camera
    // darkens the face.
    Backlight,
};

LightProblem lightProblem(const Lighting& lighting);

// Whether the face in `face`, a greyscale image, is lit so dimly, flatly or from
// one side that its landmarks land better once its contrast is evened out.
bool poorlyLit(const cv::Mat& face);

} // namespace libero
