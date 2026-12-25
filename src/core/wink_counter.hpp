#pragma once

#include "core/clock.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>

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
    // The keys of each key rule, in their order.
    PressKey1,
    PressKey2,
    PressKey3,
};

// How many key rules there are: key_1 to key_3 in settings.yml.
inline constexpr std::size_t kKeyRules = 3;

// The key rule whose keys `command` presses, or nothing.
std::optional<std::size_t> keyRuleOf(Command command);

// A wink count that presses keys, named as parseKeyPress reads them. An empty
// `keys` turns the rule off and leaves its count to other commands.
struct KeyRule
{
    int winks = 0;
    std::string keys;

    bool operator==(const KeyRule&) const = default;
};

struct WinkRules
{
    int scrollDown = 2;
    int scrollUp = 3;
    int togglePause = 4;
    int autoScroll = 5;
    // A blink closes both eyes, a wink only one. Blinks count by default, so people
    // who cannot wink can blink instead.
    bool countBlinks = true;
    std::chrono::milliseconds gap{700};
    std::chrono::milliseconds longest{1000};
    // Natural blinks are quick, so a blink counts only if it lasts this long. A
    // wink with one eye counts however quick it is.
    std::chrono::milliseconds shortestBlink{100};
    std::array<KeyRule, kKeyRules> keyRules{{{6, {}}, {7, {}}, {8, {}}}};

    bool operator==(const WinkRules&) const = default;
};

// Counts quick winks and runs the command for that count once the eyes have
// stayed open for `gap`. Everyone blinks all the time, so a single wink never
// runs anything, and a blink quicker than `shortestBlink` is not counted at all.
// Closing the eyes for longer than `longest` drops the count, so the user can
// rest them. While paused, only the pause count is recognised. A pause ends
// scrolling on its own, which a resume leaves off.
class WinkCounter
{
  public:
    explicit WinkCounter(WinkRules rules = {});

    // `closedEyes` is how many eyes are closed: 0, 1 for a wink or 2 for a blink.
    Command update(int closedEyes, Clock::time_point now);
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
    void measure(int closedEyes, Clock::time_point now);
    void changeTo(bool closed, Clock::time_point at);
    // Whether a closing of this length was meant, unlike a natural blink.
    bool counts(Clock::duration length) const;

    WinkRules rules_;
    int count_ = 0;
    bool paused_ = false;
    bool autoScrolling_ = false;
    // The eyes are closed from the first one shutting until both are open.
    bool closed_ = false;
    Clock::time_point closedAt_{};
    Clock::time_point openedAt_{};
    std::optional<Clock::time_point> changeSince_;
    // How long one eye alone and both eyes were shut since they were last open.
    Clock::duration alone_{};
    Clock::duration together_{};
    // The last frame.
    int closedEyes_ = 0;
    Clock::time_point updatedAt_{};
};

} // namespace libero
