#include "core/eye_state.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <utility>
#include <vector>

namespace libero
{
namespace
{

// The baseline is the median of the open frames from the last ten seconds, so it
// follows the same stretch of time at any frame rate. It needs thirty frames to be
// trusted, so a face that was away for longer than the window calibrates again.
constexpr std::size_t kCalibrationFrames = 30;
constexpr auto kBaselineWindow = std::chrono::seconds(10);

double median(std::vector<double> values)
{
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::nth_element(values.begin(), middle, values.end());
    return *middle;
}

} // namespace

EyeState::EyeState(EyeThresholds thresholds) : thresholds_(thresholds) {}

bool EyeState::update(double ear, Clock::time_point now)
{
    ear_ = ear;
    if (!calibrated())
    {
        learn(ear, now);
        return false;
    }

    const double ratio = closed_ ? thresholds_.openRatio : thresholds_.closeRatio;
    closed_ = ear < baseline_ * ratio;
    if (!closed_)
        learn(ear, now);
    return closed_;
}

bool EyeState::calibrated() const
{
    return openSamples_.size() >= kCalibrationFrames;
}

double EyeState::openness() const
{
    return calibrated() && baseline_ > 0.0 ? ear_ / baseline_ : 0.0;
}

void EyeState::learn(double ear, Clock::time_point now)
{
    openSamples_.push_back({now, ear});
    while (now - openSamples_.front().at > kBaselineWindow)
        openSamples_.pop_front();

    std::vector<double> ears(openSamples_.size());
    std::ranges::transform(openSamples_, ears.begin(), &Sample::ear);
    baseline_ = median(std::move(ears));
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
