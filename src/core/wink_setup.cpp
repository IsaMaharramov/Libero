#include "core/wink_setup.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <utility>

namespace libero
{
namespace
{

using std::chrono::milliseconds;

// Loose limits find a wink however far it closes the eyes: closing starts below
// the first openness and ends above the second. A dip that stays above the
// third is the eyes narrowing, not a wink. One that takes the other eye below the
// first as well may be a natural blink.
constexpr double kClosing = 0.8;
constexpr double kOpening = 0.9;
constexpr double kDeepestTwitch = 0.7;
// Longer closings are the user resting their eyes, and longer gaps a pause
// between tries, which also ends a row of blinks.
constexpr Clock::duration kLongestWink = std::chrono::seconds(2);
constexpr Clock::duration kLongestGap = std::chrono::seconds(2);
// Time counts only while a face is in view, so the setup waits for a user who
// has not sat down yet. A stalled camera counts as one long frame.
constexpr Clock::duration kTimeLimit = std::chrono::seconds(30);
constexpr Clock::duration kLongestFrame = milliseconds(500);
// The user gets a moment to read the request and look down, and then the eyes
// are measured for two seconds.
constexpr Clock::duration kLookDownStart = std::chrono::seconds(1);
constexpr Clock::duration kLookDownEnd = std::chrono::seconds(3);
// Eyes that narrow looking down nearly as far as in a wink cannot be told apart
// from a wink by how open they are. Then winks come first.
constexpr double kLookDownMargin = 0.1;

// The fitted wink times are never shorter than the usual ones, which suit fast
// winks, nor so long that every command keeps the user waiting.
constexpr milliseconds kShortestGap{700};
constexpr milliseconds kLongestFittedGap{2000};
constexpr milliseconds kShortestLongestWink{1000};
constexpr milliseconds kLongestLongestWink{3000};
// A blink counts once it lasts half as long as the quickest blink of the setup,
// which leaves room for quicker ones later and still drops most natural blinks.
constexpr milliseconds kShortestShortestBlink{100};
constexpr milliseconds kLongestShortestBlink{300};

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

// The value a `share` of `values` lies below, such as 0.5 for the median.
double quantile(std::vector<double> values, double share)
{
    const auto at = values.begin() + static_cast<std::ptrdiff_t>(static_cast<double>(values.size()) * share);
    std::nth_element(values.begin(), at, values.end());
    return *at;
}

} // namespace

double WinkSetup::Wink::lowest() const
{
    return std::ranges::min(trace, {}, &Sample::openness).openness;
}

// From the first sample below the close ratio to the next above the open ratio.
Clock::duration WinkSetup::Wink::counted(const EyeThresholds& eyes) const
{
    const auto shut =
        std::ranges::find_if(trace, [&](const Sample& s) { return s.openness < eyes.closeRatio; });
    if (shut == trace.end())
        return Clock::duration::zero();
    const auto open =
        std::find_if(shut, trace.end(), [&](const Sample& s) { return s.openness > eyes.openRatio; });
    return (open == trace.end() ? trace.back().at : open->at) - shut->at;
}

void WinkSetup::update(const std::optional<PerEye<double>>& openness, Clock::time_point now)
{
    if (finished())
        return;
    if (openness && lastUpdate_)
        waited_ += std::min(now - *lastUpdate_, kLongestFrame);
    lastUpdate_ = now;

    if (!openness)
    {
        // Part of a wink is no measure of it.
        dip_.clear();
        faceLostAt_ = now;
    }
    else if (step_ == Step::Winks)
        watchWinks(*openness, now);
    else if (waited_ >= kLookDownStart)
        lookDownSamples_.push_back(std::ranges::min(*openness));
    advance();
}

void WinkSetup::watchWinks(const PerEye<double>& openness, Clock::time_point now)
{
    const double lower = std::ranges::min(openness);
    if (dip_.empty())
    {
        if (!blinks_.empty() && now - blinks_.back().end() > kLongestGap)
            blinks_.clear();
        if (lower >= kClosing)
        {
            openSamples_.push_back(lower);
            return;
        }
        dipLowest_ = openness;
    }
    for (std::size_t eye = 0; eye < kEyeCount; ++eye)
        dipLowest_[eye] = std::min(dipLowest_[eye], openness[eye]);
    dip_.push_back({now, lower});
    if (lower > kOpening)
        endDip();
}

void WinkSetup::endDip()
{
    Wink wink{std::exchange(dip_, {}), std::ranges::max(dipLowest_), {}};
    if (wink.lowest() >= kDeepestTwitch || wink.length() > kLongestWink)
        return;
    const bool blink = wink.otherLowest < kClosing;
    if (blink && wink.counted(EyeThresholds{}) < kShortestShortestBlink)
        return;
    std::vector<Wink>& winks = blink ? blinks_ : winks_;
    wink.gap = gapSince(winks, wink.trace.front().at);
    winks.push_back(std::move(wink));
}

Clock::duration WinkSetup::gapSince(const std::vector<Wink>& winks, Clock::time_point start) const
{
    if (winks.empty() || faceLostAt_ > winks.back().end())
        return Clock::duration::zero();
    const Clock::duration gap = start - winks.back().end();
    return gap <= kLongestGap ? gap : Clock::duration::zero();
}

int WinkSetup::winks() const
{
    return static_cast<int>(std::max(winks_.size(), blinks_.size()));
}

void WinkSetup::advance()
{
    if (step_ == Step::Winks && (winks() >= kWinks || waited_ >= kTimeLimit))
    {
        // Fewer blinks in a row are no sign that the user blinks on purpose.
        if (blinks_.size() >= kWinks)
            winks_ = std::move(blinks_);
        blinks_.clear();
        // Without a wink there is nothing to tell looking down apart from.
        step_ = winks_.empty() ? Step::Done : Step::LookDown;
        waited_ = {};
    }
    else if (step_ == Step::LookDown && waited_ >= kLookDownEnd)
        step_ = Step::Done;
}

double WinkSetup::openLevel() const
{
    // A low share rather than the lowest sample, which may be a glitch.
    return openSamples_.empty() ? kOpening : quantile(openSamples_, 0.1);
}

double WinkSetup::lookDownLevel() const
{
    // The middle sample, as the user may blink meanwhile.
    return lookDownSamples_.empty() ? 1.0 : quantile(lookDownSamples_, 0.5);
}

// The close ratio sits halfway between the shallowest wink and how open the eyes
// stay otherwise, and the open ratio halfway between the close ratio and that
// openness, so both catch every wink seen with room to spare.
Settings WinkSetup::fitted(Settings settings) const
{
    if (winks_.empty())
        return settings;

    double shallowest = 0.0;
    Clock::duration longestWink{};
    Clock::duration widestGap{};
    for (const Wink& wink : winks_)
    {
        shallowest = std::max(shallowest, wink.lowest());
        longestWink = std::max(longestWink, wink.length());
        widestGap = std::max(widestGap, wink.gap);
    }

    double open = openLevel();
    if (const double lookingDown = lookDownLevel(); lookingDown > shallowest + kLookDownMargin)
        open = std::min(open, lookingDown);
    const double closeRatio = hundredths(std::clamp((shallowest + open) / 2, 0.3, 0.8));
    const double openRatio = hundredths(std::clamp((closeRatio + open) / 2, closeRatio + 0.05, 0.9));
    settings.eyes = {closeRatio, openRatio};

    settings.winks.gap = fiftieths(widestGap * 3 / 2, kShortestGap, kLongestFittedGap);
    settings.winks.longest = fiftieths(longestWink * 2, kShortestLongestWink, kLongestLongestWink);
    fitBlinks(settings.winks, settings.eyes);
    return settings;
}

// Blinks are left out if the other eye stayed well open in every wink. Otherwise it
// may shut in a later wink too, which makes that a blink. A blink is counted only
// once it lasts long enough.
void WinkSetup::fitBlinks(WinkRules& winks, const EyeThresholds& eyes) const
{
    const double wellOpen = std::min(eyes.openRatio, kClosing);
    winks.countBlinks =
        std::ranges::any_of(winks_, [&](const Wink& wink) { return wink.otherLowest < wellOpen; });

    std::optional<Clock::duration> quickest;
    for (const Wink& wink : winks_)
    {
        if (wink.otherLowest < eyes.closeRatio)
            quickest = std::min(quickest.value_or(Clock::duration::max()), wink.counted(eyes));
    }
    if (quickest)
        winks.shortestBlink = fiftieths(*quickest / 2, kShortestShortestBlink, kLongestShortestBlink);
}

} // namespace libero
