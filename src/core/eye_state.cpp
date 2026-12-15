#include "core/eye_state.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace libero
{
namespace
{

// At 30 fps: one second to calibrate, then a rolling ten-second baseline.
constexpr std::size_t kCalibrationFrames = 30;
constexpr std::size_t kBaselineFrames = 300;

double median(const std::deque<double>& values)
{
    std::vector<double> sorted(values.begin(), values.end());
    const auto middle = sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2);
    std::nth_element(sorted.begin(), middle, sorted.end());
    return *middle;
}

} // namespace

EyeState::EyeState(EyeThresholds thresholds) : thresholds_(thresholds) {}

bool EyeState::update(double ear)
{
    if (!calibrated())
    {
        learn(ear);
        return false;
    }

    const double ratio = closed_ ? thresholds_.openRatio : thresholds_.closeRatio;
    closed_ = ear < baseline_ * ratio;
    if (!closed_)
        learn(ear);
    return closed_;
}

bool EyeState::calibrated() const
{
    return openSamples_.size() >= kCalibrationFrames;
}

void EyeState::learn(double ear)
{
    openSamples_.push_back(ear);
    if (openSamples_.size() > kBaselineFrames)
        openSamples_.pop_front();
    baseline_ = median(openSamples_);
}

EyePair::EyePair(EyeThresholds thresholds) : eyes_{EyeState(thresholds), EyeState(thresholds)} {}

bool EyePair::update(const PerEye<double>& ears)
{
    bool anyClosed = false;
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
    {
        if (eyes_[eye].update(ears[eye]))
            anyClosed = true;
    }
    return anyClosed;
}

bool EyePair::calibrated() const
{
    return std::ranges::all_of(eyes_, &EyeState::calibrated);
}

} // namespace libero
