#pragma once

#include <chrono>

namespace libero
{

// Frames are timed with a monotonic clock, so a change of the system time can
// neither fake a wink nor swallow one.
using Clock = std::chrono::steady_clock;

} // namespace libero
