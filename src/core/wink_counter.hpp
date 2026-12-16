#pragma once

#include "core/clock.hpp"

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
    ToggleAutoScroll,
    // While scrolling on its own, the scroll counts change its pace instead.
    Faster,
    Slower,
};

struct WinkRules
{
    int scrollDown = 2;
    int scrollUp = 3;
    int togglePause = 4;
    int autoScroll = 5;
    std::chrono::milliseconds gap{700};
    std::chrono::milliseconds longest{1000};

    bool operator==(const WinkRules&) const = default;
};

// Counts quick winks and runs the command for that count once the eyes have
// stayed open for `gap`. Everyone blinks all the time, so a single wink never
// runs anything. Closing the eyes for longer than `longest` drops the count, so
// the user can rest them. While paused, only the pause count is recognised. A
// pause ends scrolling on its own, which a resume leaves off.
class WinkCounter
{
  public:
    explicit WinkCounter(WinkRules rules = {});

    Command update(bool eyesClosed, Clock::time_point now);
    void cancel();
    // Drops the count so far, which the old rules may have meant otherwise. A
    // pause stays, and so does scrolling on its own.
    void setRules(const WinkRules& rules);

    int count() const { return count_; }
    bool paused() const { return paused_; }
    bool autoScrolling() const { return autoScrolling_; }
    // The command the winks counted so far would run.
    Command pending() const;
    const WinkRules& rules() const { return rules_; }

  private:
    void changeTo(bool closed, Clock::time_point at);

    WinkRules rules_;
    int count_ = 0;
    bool paused_ = false;
    bool autoScrolling_ = false;
    bool closed_ = false;
    Clock::time_point changedAt_{};
    std::optional<Clock::time_point> changeSince_;
};

} // namespace libero
