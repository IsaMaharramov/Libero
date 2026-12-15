#pragma once

#include <chrono>
#include <optional>

namespace libero
{

enum class Command
{
    None,
    ScrollDown,
    ScrollUp,
    TogglePause,
};

struct HoldTimings
{
    std::chrono::milliseconds scrollDown{1200};
    std::chrono::milliseconds scrollUp{2700};
    std::chrono::milliseconds togglePause{4500};
    std::chrono::milliseconds cancel{9000};
    std::chrono::milliseconds release{120};

    bool operator==(const HoldTimings&) const = default;
};

// Turns how long the eyes stay closed into a command. A longer hold moves through
// scroll down, scroll up and pause, and past `cancel` it does nothing. The command
// runs once the eyes have stayed open for `release`, so one jittery frame cannot
// end a hold early. While paused, only the pause hold is recognised.
class HoldGesture
{
  public:
    using Clock = std::chrono::steady_clock;

    explicit HoldGesture(HoldTimings timings = {});

    Command update(bool eyesClosed, Clock::time_point now);
    void cancel();

    Command armed() const { return armed_; }
    bool paused() const { return paused_; }
    Clock::duration held(Clock::time_point now) const;
    const HoldTimings& timings() const { return timings_; }

  private:
    Command commandAfter(Clock::duration held) const;

    HoldTimings timings_;
    Command armed_ = Command::None;
    bool paused_ = false;
    std::optional<Clock::time_point> closedSince_;
    std::optional<Clock::time_point> openSince_;
};

} // namespace libero
