#pragma once

#include "core/clock.hpp"

#include <optional>

namespace libero
{

// Frames per second over a window that fades with time: frames and seconds are
// summed with the same weights, which fall to 1/e after half a second. Fading by
// time rather than by frame count follows a change equally fast at any rate, and
// a steady rate reads exactly.
class FrameRate
{
  public:
    void tick(Clock::time_point now);

    // Zero until the second frame.
    double fps() const;

  private:
    std::optional<Clock::time_point> last_;
    double frames_ = 0.0;
    double seconds_ = 0.0;
};

} // namespace libero
