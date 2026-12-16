#pragma once

#include "core/auto_scroll.hpp"
#include "core/clock.hpp"
#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/settings.hpp"
#include "core/wink_counter.hpp"

#include <optional>

namespace libero
{

// Turns the eye measurements of each camera frame into commands. It learns the
// user's open eyes, counts winks, drops a half-counted command when the face
// stays out of view, and times scrolling on its own.
class Controller
{
  public:
    explicit Controller(const Settings& settings);

    // `ears` holds the eye aspect ratio of each eye, or nothing when the frame
    // shows no face.
    Command update(const std::optional<PerEye<double>>& ears, Clock::time_point now);
    // Whether the last update made a step of scrolling on its own due.
    bool autoScrollStepDue() const { return autoScrollStepDue_; }

    // Drops a half-counted command, for example when the camera goes away.
    void cancel() { winks_.cancel(); }

    // Takes new settings. The calibration, a pause and scrolling on its own stay,
    // so a change to settings.yml neither makes the user wait nor resumes scrolling.
    void configure(const Settings& settings);

    const EyePair& eyes() const { return eyes_; }
    const WinkCounter& winks() const { return winks_; }
    const AutoScroll& autoScroll() const { return autoScroll_; }

  private:
    // Updates the eyes and the wink count with one frame.
    Command readWinks(const std::optional<PerEye<double>>& ears, Clock::time_point now);
    bool eyesClosed() const;

    EyePair eyes_;
    WinkCounter winks_;
    AutoScroll autoScroll_;
    bool countBlinks_;
    bool autoScrollStepDue_ = false;
    Clock::time_point lastFaceSeen_{};
};

} // namespace libero
