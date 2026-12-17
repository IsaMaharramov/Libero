#pragma once

#include "app/preview.hpp"
#include "core/lighting.hpp"

#include <string_view>

namespace libero
{

// What the preview says about the tracking state. How the camera image is lit
// explains most frames without a face, and much unreliable tracking.
PreviewText describe(const PreviewState& state, const Lighting& lighting);

// What the preview says while the face models load.
PreviewText describeLoading(std::string_view notice);

// What the preview says while the camera sends no frames.
PreviewText describeCameraWait(int camera, std::string_view notice);

} // namespace libero
