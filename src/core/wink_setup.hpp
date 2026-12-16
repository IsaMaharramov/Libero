#pragma once

#include "core/clock.hpp"
#include "core/settings.hpp"

#include <optional>
#include <vector>

namespace libero
{

// Watches the user wink a few times and fits the settings to how they wink: the
// eye ratios to how far their eyes close and how open they stay otherwise, and
// the wink times to how long their winks and the gaps between them last.
class WinkSetup
{
  public:
    // The winks the setup asks for.
    static constexpr int kWinks = 3;

    // `openness` is how open the more closed eye is, as a share of its usual open
    // size, or nothing while no calibrated face is in view.
    void update(std::optional<double> openness, Clock::time_point now);

    int winks() const { return static_cast<int>(winks_.size()); }
    // Once it has seen enough winks, or has waited long enough for them.
    bool finished() const;
    // `settings` fitted to the winks seen. Unchanged when there were none.
    Settings fitted(Settings settings) const;

  private:
    struct Wink
    {
        double lowest;          // openness at the deepest point
        Clock::duration length; // from closing to opening again
        Clock::duration gap;    // the eyes were open since the wink before; zero if unknown
    };

    void endDip(Clock::time_point now);
    // How open the eyes are at their lowest while not winking.
    double openLevel() const;

    std::vector<Wink> winks_;
    std::vector<double> openSamples_;
    std::optional<Clock::time_point> dipStart_; // while the eyes are closing
    double dipLowest_ = 1.0;
    std::optional<Clock::time_point> lastWinkEnd_;
    std::optional<Clock::time_point> lastUpdate_;
    Clock::duration waited_{};
};

} // namespace libero
