#pragma once

#include "core/clock.hpp"

#include <chrono>
#include <optional>

namespace libero
{

// Neither the settings nor winks take the time between two steps out of this range.
inline constexpr std::chrono::milliseconds kShortestAutoScrollInterval{500};
inline constexpr std::chrono::milliseconds kLongestAutoScrollInterval{300'000};

// Times scrolling on its own: a step each time the user has watched the screen
// for `interval`. Winks can make the interval shorter or longer.
class AutoScroll
{
  public:
    explicit AutoScroll(std::chrono::milliseconds interval);

    // Takes the interval from new settings. One changed by winks stays, unless
    // the setting itself changed.
    void configure(std::chrono::milliseconds interval);
    void faster();
    void slower();

    // Starts timing the first step.
    void restart();
    // Adds the time since the last call, if the user was watching, and returns
    // true when that makes a step due.
    bool advance(bool watching, Clock::time_point now);

    std::chrono::milliseconds interval() const { return interval_; }

  private:
    std::chrono::milliseconds configured_;
    std::chrono::milliseconds interval_;
    Clock::duration watched_{};
    std::optional<Clock::time_point> lastCall_;
};

} // namespace libero
