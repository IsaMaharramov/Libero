#pragma once

#include "core/clock.hpp"
#include "core/eye_level.hpp"
#include "core/landmarks.hpp"

#include <cstddef>
#include <optional>

namespace libero
{

struct EyeThresholds
{
    double closeRatio = 0.65;
    double openRatio = 0.80;

    bool operator==(const EyeThresholds&) const = default;
};

// Decides whether one eye is closed by comparing its eye aspect ratio with the
// user's own open-eye value, learned from recent open frames. Separate close and
// open ratios stop landmark jitter from flipping the state back and forth.
//
// That value can stop fitting at once, for example when the user leans back or
// turns to the camera again, and then an open eye reads as closed. It gives itself
// away by blinking, which a shut eye cannot do, and is measured afresh.
class EyeState
{
  public:
    explicit EyeState(EyeThresholds thresholds = {});

    // Returns true while the eye is closed.
    bool update(double ear, Clock::time_point now);
    // Applies from the next update on. The learned baseline stays.
    void setThresholds(EyeThresholds thresholds) { thresholds_ = thresholds; }

    bool calibrated() const { return openLevel_.ready(); }
    bool closed() const { return closed_; }
    double baseline() const { return openLevel_.value(); }
    // The last measurement as a share of the baseline: about 1 while the eye is
    // open and near 0 when it is shut. 0 until calibrated.
    double openness() const;
    const EyeThresholds& thresholds() const { return thresholds_; }

  private:
    // Whether the closed eye has just closed further and opened again, as in a blink.
    bool blinked(double ear, Clock::time_point now);

    EyeThresholds thresholds_;
    EyeLevel openLevel_;   // learned while the eye is open
    EyeLevel closedLevel_; // learned since it closed
    std::optional<Clock::time_point> dipSince_;
    Clock::time_point seenAt_{};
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
