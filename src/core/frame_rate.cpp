#include "core/frame_rate.hpp"

#include <chrono>
#include <cmath>

namespace libero
{
namespace
{

constexpr double kFadeSeconds = 0.5;

} // namespace

void FrameRate::tick(Clock::time_point now)
{
    if (last_)
    {
        const double interval = std::chrono::duration<double>(now - *last_).count();
        const double fade = std::exp(-interval / kFadeSeconds);
        frames_ = frames_ * fade + 1.0;
        seconds_ = seconds_ * fade + interval;
    }
    last_ = now;
}

double FrameRate::fps() const
{
    return seconds_ > 0.0 ? frames_ / seconds_ : 0.0;
}

} // namespace libero
