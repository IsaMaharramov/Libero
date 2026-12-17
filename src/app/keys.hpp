#pragma once

#include "core/preview_key.hpp"

namespace libero
{

// The key that cv::waitKeyEx reported, which comes in each window system's own
// codes: GTK keeps the modifier keys above the lowest 16 bits, where Windows puts
// the keys that type no character.
PreviewKey readKey(int code);

} // namespace libero
