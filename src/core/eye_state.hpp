#pragma once

#include <deque>

namespace libero
{

struct EyeThresholds
{
    double closeRatio = 0.65;
    double openRatio = 0.80;

    bool operator==(const EyeThresholds&) const = default;
};

// Decides whether the eyes are closed by comparing the eye aspect ratio with the
// user's own open-eye value: the median of recent open frames. Separate close and
// open ratios stop landmark jitter from flipping the state back and forth.
class EyeState
{
  public:
    explicit EyeState(EyeThresholds thresholds = {});

    bool update(double ear);

    bool calibrated() const;
    bool closed() const { return closed_; }
    double baseline() const { return baseline_; }

  private:
    void learn(double ear);

    EyeThresholds thresholds_;
    std::deque<double> openSamples_;
    double baseline_ = 0.0;
    bool closed_ = false;
};

} // namespace libero
