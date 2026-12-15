#pragma once

#include "app/preview.hpp"

namespace libero
{

// What the preview says about the tracking state. `brightness` is the camera
// image's mean, from 0 to 255, which explains most frames without a face.
PreviewText describe(const PreviewState& state, double brightness);

} // namespace libero
