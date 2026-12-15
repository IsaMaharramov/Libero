#pragma once

#include "app/face_tracker.hpp"
#include "core/clock.hpp"
#include "core/eye_state.hpp"
#include "core/frame_rate.hpp"
#include "core/settings.hpp"
#include "core/wink_counter.hpp"

#include <filesystem>
#include <optional>

namespace libero
{

// The camera loop: track the face, count winks into scroll commands and show the
// preview window.
class App
{
  public:
    App(const Settings& settings, const std::filesystem::path& modelDir);

    // Runs until the user presses Esc or closes the preview window.
    void run();

  private:
    void process(const std::optional<Landmarks>& landmarks, Clock::time_point now);

    Settings settings_;
    FaceTracker tracker_;
    EyePair eyes_;
    WinkCounter winks_;
    FrameRate frameRate_;
    Clock::time_point lastFaceSeen_{};
};

} // namespace libero
