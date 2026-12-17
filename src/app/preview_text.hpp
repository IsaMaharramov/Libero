#pragma once

#include "app/preview.hpp"

#include <string_view>

namespace libero
{

// What the preview says about the tracking state. `brightness` is the camera
// image's mean, from 0 to 255, which explains most frames without a face.
PreviewText describe(const PreviewState& state, double brightness);

// What the preview says while the face models load.
PreviewText describeLoading(std::string_view notice);

// What the preview says while the camera sends no frames.
PreviewText describeCameraWait(int camera, std::string_view notice);

} // namespace libero
