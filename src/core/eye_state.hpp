#pragma once

#include "core/clock.hpp"
#include "core/landmarks.hpp"

#include <cstddef>
#include <deque>

namespace libero
{

struct EyeThresholds
{
    double closeRatio = 0.65;
    double openRatio = 0.80;

    bool operator==(const EyeThresholds&) const = default;
};

// Decides whether one eye is closed by comparing its eye aspect ratio with the
// user's own open-eye value: the median of recent open frames. Separate close and
// open ratios stop landmark jitter from flipping the state back and forth.
class EyeState
{
  public:
    explicit EyeState(EyeThresholds thresholds = {});

    // Returns true while the eye is closed.
    bool update(double ear, Clock::time_point now);

    bool calibrated() const;
    bool closed() const { return closed_; }
    double baseline() const { return baseline_; }

  private:
    struct Sample
    {
        Clock::time_point at;
        double ear;
    };

    void learn(double ear, Clock::time_point now);

    EyeThresholds thresholds_;
    std::deque<Sample> openSamples_;
    double baseline_ = 0.0;
    bool closed_ = false;
};

// Both eyes of the tracked face, each with its own baseline. A wink with either
// eye closes the pair, and so does a blink with both, so people who cannot wink
// can blink instead.
class EyePair
{
  public:
    explicit EyePair(EyeThresholds thresholds = {});

    // Returns true while either eye is closed.
    bool update(const PerEye<double>& ears, Clock::time_point now);

    bool calibrated() const;
    bool closed(std::size_t eye) const { return eyes_[eye].closed(); }

  private:
    PerEye<EyeState> eyes_;
};

} // namespace libero
