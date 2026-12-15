#pragma once

#include "app/face_tracker.hpp"
#include "core/eye_state.hpp"
#include "core/hold_gesture.hpp"
#include "core/settings.hpp"

#include <filesystem>
#include <optional>

namespace libero
{

// The camera loop: track the face, turn eye holds into scroll commands and show
// the preview window.
class App
{
  public:
    App(const Settings& settings, const std::filesystem::path& modelDir);

    // Runs until the user presses Esc or closes the preview window.
    void run();

  private:
    using Clock = HoldGesture::Clock;

    void process(const std::optional<Landmarks>& landmarks, Clock::time_point now);
    void announceArmedCommand();

    Settings settings_;
    FaceTracker tracker_;
    EyeState eyes_;
    HoldGesture gesture_;
    Command lastArmed_ = Command::None;
    Clock::time_point lastFaceSeen_{};
};

} // namespace libero
