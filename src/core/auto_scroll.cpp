#include "core/auto_scroll.hpp"

#include <algorithm>

namespace libero
{
namespace
{

// Each wink command changes the interval by this factor, so a few winks go a
// long way at any pace.
constexpr double kPaceFactor = 1.25;
// A stalled camera can leave seconds between two frames, which must not count as
// seconds of reading.
constexpr std::chrono::milliseconds kLongestFrame{500};

std::chrono::milliseconds scaled(std::chrono::milliseconds interval, double factor)
{
    return std::clamp(std::chrono::round<std::chrono::milliseconds>(interval * factor),
                      kShortestAutoScrollInterval, kLongestAutoScrollInterval);
}

} // namespace

AutoScroll::AutoScroll(std::chrono::milliseconds interval, bool smooth)
    : configured_(interval), interval_(interval), smooth_(smooth)
{
}

void AutoScroll::configure(std::chrono::milliseconds interval, bool smooth)
{
    smooth_ = smooth;
    if (interval == configured_)
        return;
    configured_ = interval;
    interval_ = interval;
}

void AutoScroll::faster()
{
    interval_ = scaled(interval_, 1 / kPaceFactor);
}

void AutoScroll::slower()
{
    interval_ = scaled(interval_, kPaceFactor);
}

void AutoScroll::restart()
{
    progress_ = 0.0;
    lastCall_.reset();
}

// The progress is a share of a step rather than a time, so a new interval
// neither loses it nor turns it into several steps at once.
int AutoScroll::advance(bool watching, Clock::time_point now)
{
    if (watching && lastCall_)
    {
        const auto elapsed = std::min<Clock::duration>(now - *lastCall_, kLongestFrame);
        progress_ += std::chrono::duration<double>(elapsed) / interval_;
    }
    lastCall_ = now;

    int units = 0;
    if (smooth_)
        units = static_cast<int>(progress_ * kUnitsPerStep);
    else if (progress_ >= 1.0)
        units = kUnitsPerStep;
    progress_ -= static_cast<double>(units) / kUnitsPerStep;
    return units;
}

} // namespace libero
