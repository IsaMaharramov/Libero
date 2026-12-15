#pragma once

#include "core/hold_gesture.hpp"
#include "core/landmarks.hpp"

#include <opencv2/core.hpp>

#include <optional>

namespace libero
{

struct PreviewState
{
    const std::optional<Landmarks>& landmarks;
    const HoldGesture& gesture;
    bool calibrating;
    HoldGesture::Clock::time_point now;
};

// Scales the camera frame to `width` pixels and draws the tracking status on it.
cv::Mat renderPreview(const cv::Mat& frame, int width, const PreviewState& state);

} // namespace libero
