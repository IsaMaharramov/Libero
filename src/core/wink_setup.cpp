#include "core/wink_setup.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iterator>

namespace libero
{
namespace
{

using std::chrono::milliseconds;

// Loose limits find a wink however far it closes the eyes: closing starts below
// the first openness and ends above the second. A dip that stays above the
// third is the eyes narrowing, not a wink.
constexpr double kClosing = 0.8;
constexpr double kOpening = 0.9;
constexpr double kDeepestTwitch = 0.7;
// Longer closings are the user resting their eyes, and longer gaps a pause
// between tries.
constexpr Clock::duration kLongestWink = std::chrono::seconds(2);
constexpr Clock::duration kLongestGap = std::chrono::seconds(2);
// Time counts only while a face is in view, so the setup waits for a user who
// has not sat down yet. A stalled camera counts as one long frame.
constexpr Clock::duration kTimeLimit = std::chrono::seconds(30);
constexpr Clock::duration kLongestFrame = milliseconds(500);

// The fitted wink times are never shorter than the usual ones, which suit fast
// winks, nor so long that every command keeps the user waiting.
constexpr milliseconds kShortestGap{700};
constexpr milliseconds kLongestFittedGap{2000};
constexpr milliseconds kShortestLongestWink{1000};
constexpr milliseconds kLongestLongestWink{3000};

double hundredths(double value)
{
    return std::round(value * 100) / 100;
}

// Rounded to 50 ms, which reads better in settings.yml than the measurement.
milliseconds fiftieths(Clock::duration time, milliseconds shortest, milliseconds longest)
{
    const auto rounded =
        milliseconds(std::lround(std::chrono::duration<double, std::milli>(time).count() / 50) * 50);
    return std::clamp(rounded, shortest, longest);
}

} // namespace

void WinkSetup::update(std::optional<double> openness, Clock::time_point now)
{
    if (finished())
        return;
    if (openness && lastUpdate_)
        waited_ += std::min(now - *lastUpdate_, kLongestFrame);
    lastUpdate_ = now;

    // Part of a wink is no measure of it.
    if (!openness)
    {
        dipStart_.reset();
        lastWinkEnd_.reset();
        return;
    }

    if (dipStart_)
    {
        dipLowest_ = std::min(dipLowest_, *openness);
        if (*openness > kOpening)
            endDip(now);
    }
    else if (*openness < kClosing)
    {
        dipStart_ = now;
        dipLowest_ = *openness;
    }
    else
    {
        openSamples_.push_back(*openness);
    }
}

void WinkSetup::endDip(Clock::time_point now)
{
    const Clock::duration length = now - *dipStart_;
    if (dipLowest_ < kDeepestTwitch && length <= kLongestWink)
    {
        const Clock::duration gap = lastWinkEnd_ ? *dipStart_ - *lastWinkEnd_ : Clock::duration::zero();
        winks_.push_back({dipLowest_, length, gap <= kLongestGap ? gap : Clock::duration::zero()});
        lastWinkEnd_ = now;
    }
    dipStart_.reset();
}

bool WinkSetup::finished() const
{
    return winks() >= kWinks || waited_ >= kTimeLimit;
}

double WinkSetup::openLevel() const
{
    if (openSamples_.empty())
        return kOpening;
    // A low share rather than the lowest sample, which may be a glitch.
    std::vector<double> samples = openSamples_;
    const auto low = samples.begin() + static_cast<std::ptrdiff_t>(samples.size() / 10);
    std::nth_element(samples.begin(), low, samples.end());
    return *low;
}

// The close ratio sits halfway between the shallowest wink and the eyes' usual
// openness, and the open ratio halfway between the close ratio and that
// openness, so both catch every wink seen with room to spare.
Settings WinkSetup::fitted(Settings settings) const
{
    if (winks_.empty())
        return settings;

    const auto shallowest = std::ranges::max(winks_, {}, &Wink::lowest).lowest;
    const double open = openLevel();
    const double closeRatio = hundredths(std::clamp((shallowest + open) / 2, 0.4, 0.8));
    const double openRatio = hundredths(std::clamp((closeRatio + open) / 2, closeRatio + 0.05, 0.9));
    settings.eyes = {closeRatio, openRatio};

    const auto longestWink = std::ranges::max(winks_, {}, &Wink::length).length;
    const auto widestGap = std::ranges::max(winks_, {}, &Wink::gap).gap;
    settings.winks.gap = fiftieths(widestGap * 3 / 2, kShortestGap, kLongestFittedGap);
    settings.winks.longest = fiftieths(longestWink * 2, kShortestLongestWink, kLongestLongestWink);
    return settings;
}

} // namespace libero
