#pragma once

#include "core/clock.hpp"

#include <deque>

namespace libero
{

// How open an eye measures lately: the median of its eye aspect ratios over the
// last ten seconds, so it follows the same stretch of time at any frame rate.
class EyeLevel
{
  public:
    void learn(double ear, Clock::time_point now);

    // Whether it has seen enough frames to be trusted.
    bool ready() const;
    double value() const { return value_; }

  private:
    struct Sample
    {
        Clock::time_point at;
        double ear = 0;
    };

    std::deque<Sample> samples_;
    double value_ = 0.0;
};

} // namespace libero
