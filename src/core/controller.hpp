#pragma once

#include "core/clock.hpp"
#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/settings.hpp"
#include "core/wink_counter.hpp"

#include <optional>

namespace libero
{

// Turns the eye measurements of each camera frame into commands. It learns the
// user's open eyes, counts winks, and drops a half-counted command when the face
// stays out of view.
class Controller
{
  public:
    explicit Controller(const Settings& settings);

    // `ears` holds the eye aspect ratio of each eye, or nothing when the frame
    // shows no face.
    Command update(const std::optional<PerEye<double>>& ears, Clock::time_point now);

    // Drops a half-counted command, for example when the camera goes away.
    void cancel() { winks_.cancel(); }

    // Takes new wink and eye settings. The calibration and a pause stay, so a
    // change to settings.yml neither makes the user wait nor resumes scrolling.
    void configure(const Settings& settings);

    const EyePair& eyes() const { return eyes_; }
    const WinkCounter& winks() const { return winks_; }

  private:
    bool eyesClosed() const;

    EyePair eyes_;
    WinkCounter winks_;
    bool countBlinks_;
    Clock::time_point lastFaceSeen_{};
};

} // namespace libero
