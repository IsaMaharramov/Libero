#pragma once

#include "core/auto_scroll.hpp"
#include "core/clock.hpp"
#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/settings.hpp"
#include "core/wink_counter.hpp"
#include "core/wink_setup.hpp"

#include <optional>

namespace libero
{

// Turns the eye measurements of each camera frame into commands. It learns the
// user's open eyes, counts winks, drops a half-counted command when the face
// stays out of view, and times scrolling on its own. During a setup, winks are
// measured rather than counted.
class Controller
{
  public:
    explicit Controller(const Settings& settings);

    // `ears` holds the eye aspect ratio of each eye, or nothing when the frame
    // shows no face.
    Command update(const std::optional<PerEye<double>>& ears, Clock::time_point now);
    // How far scrolling on its own moves after the last update, in units of a
    // step: kUnitsPerStep for a whole notch or page.
    int autoScrollMove() const { return autoScrollMove_; }

    // Drops a half-counted command, for example when the camera goes away.
    void cancel() { winks_.cancel(); }

    // Starts measuring the user's winks to fit the settings to them. Winks run no
    // commands until the setup has finished.
    void startSetup();
    // The setup while it runs, or null.
    const WinkSetup* setup() const { return setup_ ? &*setup_ : nullptr; }
    // Ends the setup once it has finished and hands it over.
    std::optional<WinkSetup> takeFinishedSetup();

    // Takes new settings. The calibration, a pause and scrolling on its own stay,
    // so a change to settings.yml neither makes the user wait nor resumes scrolling.
    void configure(const Settings& settings);

    const EyePair& eyes() const { return eyes_; }
    const WinkCounter& winks() const { return winks_; }
    const AutoScroll& autoScroll() const { return autoScroll_; }

  private:
    // Updates the eyes with one frame. False while no calibrated face is in view.
    bool readEyes(const std::optional<PerEye<double>>& ears, Clock::time_point now);
    bool eyesClosed() const;

    EyePair eyes_;
    WinkCounter winks_;
    AutoScroll autoScroll_;
    std::optional<WinkSetup> setup_;
    bool countBlinks_;
    int autoScrollMove_ = 0;
    Clock::time_point lastFaceSeen_{};
};

} // namespace libero
