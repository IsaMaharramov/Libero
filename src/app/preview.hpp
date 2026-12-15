#pragma once

#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/wink_counter.hpp"

#include <opencv2/core.hpp>

#include <optional>

namespace libero
{

struct PreviewState
{
    const std::optional<Landmarks>& landmarks;
    const EyePair& eyes;
    const WinkCounter& winks;
    double fps;
};

// Scales the camera frame to `width` pixels and draws the tracking status on it.
cv::Mat renderPreview(const cv::Mat& frame, int width, const PreviewState& state);

} // namespace libero
