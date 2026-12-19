#include "core/wink_counter.hpp"

namespace libero
{
namespace
{

// A change of eye state has to last this long to count, so one mismeasured frame
// neither adds a wink nor splits one in two.
constexpr std::chrono::milliseconds kSettle{60};
constexpr int kBothEyes = 2;

constexpr auto kFirstKeyRule = static_cast<std::size_t>(Command::PressKey1);
static_assert(static_cast<std::size_t>(Command::PressKey3) == kFirstKeyRule + kKeyRules - 1);

} // namespace

std::optional<std::size_t> keyRuleOf(Command command)
{
    const auto value = static_cast<std::size_t>(command);
    if (value < kFirstKeyRule || value >= kFirstKeyRule + kKeyRules)
        return std::nullopt;
    return value - kFirstKeyRule;
}

WinkCounter::WinkCounter(WinkRules rules) : rules_(rules) {}

Command WinkCounter::update(int closedEyes, Clock::time_point now)
{
    // Without blinks, only a wink with one eye closes the eyes.
    const bool eyesClosed = rules_.countBlinks ? closedEyes > 0 : closedEyes == 1;
    // A closing is a blink once both eyes are shut at the same time.
    if (!eyesClosed && !closed_)
        blink_ = false;
    else if (eyesClosed && closedEyes == kBothEyes)
        blink_ = true;
    if (eyesClosed != closed_)
    {
        if (!changeSince_)
            changeSince_ = now;
        if (now - *changeSince_ >= kSettle)
            changeTo(eyesClosed, *changeSince_);
        return Command::None;
    }
    changeSince_.reset();

    if (closed_ || count_ == 0 || now - changedAt_ < rules_.gap)
        return Command::None;

    const Command command = pending();
    count_ = 0;
    if (command == Command::TogglePause)
    {
        paused_ = !paused_;
        autoScrolling_ = false;
    }
    else if (command == Command::ToggleAutoScroll)
        autoScrolling_ = !autoScrolling_;
    return command;
}

void WinkCounter::cancel()
{
    count_ = 0;
    closed_ = false;
    blink_ = false;
    changeSince_.reset();
}

void WinkCounter::setRules(const WinkRules& rules)
{
    rules_ = rules;
    cancel();
}

Command WinkCounter::pending() const
{
    if (count_ == rules_.togglePause)
        return Command::TogglePause;
    if (paused_)
        return Command::None;
    if (count_ == rules_.autoScroll)
        return Command::ToggleAutoScroll;
    if (count_ == rules_.scrollDown)
        return autoScrolling_ ? Command::Faster : Command::ScrollDown;
    if (count_ == rules_.scrollUp)
        return autoScrolling_ ? Command::Slower : Command::ScrollUp;
    for (std::size_t rule = 0; rule < kKeyRules; ++rule)
    {
        const KeyRule& key = rules_.keyRules[rule];
        if (!key.keys.empty() && count_ == key.winks)
            return static_cast<Command>(kFirstKeyRule + rule);
    }
    return Command::None;
}

void WinkCounter::changeTo(bool closed, Clock::time_point at)
{
    // Opening the eyes ends a wink, unless they were shut long enough to be
    // resting. A natural blink in between leaves the count as it was.
    if (closed_)
    {
        const Clock::duration length = at - changedAt_;
        if (length > rules_.longest)
            count_ = 0;
        else if (!blink_ || length >= rules_.shortestBlink)
            ++count_;
    }
    closed_ = closed;
    changedAt_ = at;
    changeSince_.reset();
}

} // namespace libero
