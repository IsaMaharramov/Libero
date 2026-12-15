#pragma once

#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/wink_counter.hpp"

#include <opencv2/core.hpp>

#include <optional>
#include <string>

namespace libero
{

struct PreviewState
{
    const std::optional<Landmarks>& landmarks;
    const EyePair& eyes;
    const WinkCounter& winks;
    Command lastCommand; // the command that just ran, while it is still shown
    double fps;
};

// Scales the camera frame to `width` pixels and draws the tracking status on it.
cv::Mat renderPreview(const cv::Mat& frame, int width, const PreviewState& state);

// A blank preview with a status and a help line, for when there is no camera frame.
cv::Mat renderMessage(cv::Size size, const std::string& status, const std::string& help);

} // namespace libero
