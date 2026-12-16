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

AutoScroll::AutoScroll(std::chrono::milliseconds interval) : configured_(interval), interval_(interval) {}

void AutoScroll::configure(std::chrono::milliseconds interval)
{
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
    watched_ = {};
    lastCall_.reset();
}

bool AutoScroll::advance(bool watching, Clock::time_point now)
{
    if (watching && lastCall_)
        watched_ += std::min<Clock::duration>(now - *lastCall_, kLongestFrame);
    lastCall_ = now;
    if (watched_ < interval_)
        return false;
    watched_ = {};
    return true;
}

} // namespace libero
