#include "core/eye_state.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <utility>

namespace libero
{
namespace
{

// Whoever is back after a longer absence may be someone else.
constexpr auto kLongestAbsence = std::chrono::seconds(10);

// A blink lowers the eye aspect ratio by more than this, and jitter by less or
// for a shorter time. An eye that stays lower for longer has not blinked.
constexpr double kBlinkDepth = 0.04;
constexpr auto kShortestBlink = std::chrono::milliseconds(90);
constexpr auto kLongestBlink = std::chrono::seconds(1);

// An eye below this share of the close ratio is shut. Squeezing it looks like a
// blink, but if that made it an open eye, jitter would soon look like winks.
constexpr double kShut = 0.7;

} // namespace

EyeState::EyeState(EyeThresholds thresholds) : thresholds_(thresholds) {}

bool EyeState::update(double ear, Clock::time_point now)
{
    if (now - seenAt_ > kLongestAbsence)
        *this = EyeState(thresholds_);
    seenAt_ = now;
    ear_ = ear;

    const bool wasClosed = closed_;
    const double ratio = wasClosed ? thresholds_.openRatio : thresholds_.closeRatio;
    closed_ = calibrated() && ear < baseline() * ratio;
    if (!closed_)
    {
        openLevel_.learn(ear, now);
        return false;
    }
    if (!wasClosed)
    {
        closedLevel_ = {};
        dipSince_.reset();
    }
    if (blinked(ear, now) && closedLevel_.value() > baseline() * thresholds_.closeRatio * kShut)
    {
        openLevel_ = closedLevel_;
        closed_ = false;
    }
    return closed_;
}

bool EyeState::blinked(double ear, Clock::time_point now)
{
    const bool lower = closedLevel_.ready() && ear < closedLevel_.value() - kBlinkDepth;
    closedLevel_.learn(ear, now);
    if (lower)
    {
        dipSince_ = dipSince_.value_or(now);
        return false;
    }
    const auto start = std::exchange(dipSince_, std::nullopt);
    return start && now - *start >= kShortestBlink && now - *start <= kLongestBlink;
}

double EyeState::openness() const
{
    return calibrated() && baseline() > 0.0 ? ear_ / baseline() : 0.0;
}

EyePair::EyePair(EyeThresholds thresholds) : eyes_{EyeState(thresholds), EyeState(thresholds)} {}

void EyePair::update(const PerEye<double>& ears, Clock::time_point now)
{
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
        eyes_[eye].update(ears[eye], now);
}

void EyePair::setThresholds(EyeThresholds thresholds)
{
    for (EyeState& eye : eyes_)
        eye.setThresholds(thresholds);
}

bool EyePair::calibrated() const
{
    return std::ranges::all_of(eyes_, &EyeState::calibrated);
}

int EyePair::closedCount() const
{
    return static_cast<int>(std::ranges::count_if(eyes_, &EyeState::closed));
}

} // namespace libero
