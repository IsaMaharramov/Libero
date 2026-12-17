#pragma once

#include "core/clock.hpp"
#include "core/landmarks.hpp"
#include "core/settings.hpp"

#include <optional>
#include <vector>

namespace libero
{

// Watches the user wink a few times and then look at the bottom of the screen,
// and fits the settings to that: the eye ratios to how far the eyes close in a
// wink and how open they stay otherwise, looking down included; the wink times to
// how long the winks and the gaps between them last; and the blink rules to
// whether the user winked with one eye or blinked with both.
class WinkSetup
{
  public:
    enum class Step
    {
        Winks,
        LookDown,
        Done,
    };

    // The winks the setup asks for.
    static constexpr int kWinks = 3;

    // `openness` is how open each eye is, as a share of its usual open size, or
    // nothing while no calibrated face is in view.
    void update(const std::optional<PerEye<double>>& openness, Clock::time_point now);

    Step step() const { return step_; }
    int winks() const { return static_cast<int>(winks_.size()); }
    bool finished() const { return step_ == Step::Done; }
    // `settings` fitted to what the setup saw. Unchanged when it saw no winks.
    Settings fitted(Settings settings) const;

  private:
    struct Sample
    {
        Clock::time_point at;
        double openness = 0;
    };

    struct Wink
    {
        std::vector<Sample> trace; // the more closed eye, from closing until open again
        double otherLowest;        // how far the other eye closed meanwhile
        Clock::duration gap;       // the eyes were open since the wink before; zero if unknown

        double lowest() const;
        Clock::duration length() const;
        // How long the wink counter sees the eyes closed with these ratios.
        Clock::duration counted(const EyeThresholds& eyes) const;
    };

    void watchWinks(const PerEye<double>& openness, Clock::time_point now);
    void endDip();
    void fitBlinks(WinkRules& winks, const EyeThresholds& eyes) const;
    // The next step once the time for this one has passed.
    void advance();
    // How open the eyes are at their lowest while not winking.
    double openLevel() const;
    // How open the eyes stayed while looking down, or 1 if that is unknown.
    double lookDownLevel() const;

    Step step_ = Step::Winks;
    std::vector<Wink> winks_;
    std::vector<double> openSamples_;
    std::vector<double> lookDownSamples_;
    std::vector<Sample> dip_; // while the eyes are closing, else empty
    PerEye<double> dipLowest_{};
    std::optional<Clock::time_point> lastWinkEnd_;
    std::optional<Clock::time_point> lastUpdate_;
    Clock::duration waited_{}; // in this step
};

} // namespace libero
