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
    // Applies from the next update on. The learned baseline stays.
    void setThresholds(EyeThresholds thresholds) { thresholds_ = thresholds; }

    bool calibrated() const;
    bool closed() const { return closed_; }
    double baseline() const { return baseline_; }
    // The last measurement as a share of the baseline: about 1 while the eye is
    // open and near 0 when it is shut. 0 until calibrated.
    double openness() const;
    const EyeThresholds& thresholds() const { return thresholds_; }

  private:
    struct Sample
    {
        Clock::time_point at;
        double ear = 0;
    };

    void learn(double ear, Clock::time_point now);

    EyeThresholds thresholds_;
    std::deque<Sample> openSamples_;
    double baseline_ = 0.0;
    double ear_ = 0.0;
    bool closed_ = false;
};

// Both eyes of the tracked face, each with its own baseline.
class EyePair
{
  public:
    explicit EyePair(EyeThresholds thresholds = {});

    void update(const PerEye<double>& ears, Clock::time_point now);
    void setThresholds(EyeThresholds thresholds);

    bool calibrated() const;
    bool closed(std::size_t eye) const { return eyes_[eye].closed(); }
    double openness(std::size_t eye) const { return eyes_[eye].openness(); }
    // 0 while both eyes are open, 1 during a wink and 2 during a blink.
    int closedCount() const;
    // Both eyes use the same thresholds.
    const EyeThresholds& thresholds() const { return eyes_.front().thresholds(); }

  private:
    PerEye<EyeState> eyes_;
};

} // namespace libero
