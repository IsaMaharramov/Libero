#pragma once

#include "core/clock.hpp"

#include <chrono>
#include <optional>

namespace libero
{

// Neither the settings nor winks take the time a step takes out of this range.
inline constexpr std::chrono::milliseconds kShortestAutoScrollInterval{500};
inline constexpr std::chrono::milliseconds kLongestAutoScrollInterval{300'000};

// A step of scrolling on its own, a notch of the wheel or a page, comes in 120
// units, as the wheel counts a notch. A smooth step turns the wheel a few units
// at a time.
inline constexpr int kUnitsPerStep = 120;

// Times scrolling on its own: a step for each `interval` the user has watched
// the screen, all at once or spread over the interval when smooth. Winks can
// make the interval shorter or longer.
class AutoScroll
{
  public:
    AutoScroll(std::chrono::milliseconds interval, bool smooth);

    // Takes new settings. An interval changed by winks stays, unless the setting
    // itself changed.
    void configure(std::chrono::milliseconds interval, bool smooth);
    void faster();
    void slower();

    // Starts timing the first step.
    void restart();
    // Adds the time since the last call, if the user was watching, and returns
    // how many units of a step to scroll for it.
    int advance(bool watching, Clock::time_point now);

    std::chrono::milliseconds interval() const { return interval_; }

  private:
    std::chrono::milliseconds configured_;
    std::chrono::milliseconds interval_;
    bool smooth_;
    double progress_ = 0.0; // share of the current step that is due
    std::optional<Clock::time_point> lastCall_;
};

} // namespace libero
