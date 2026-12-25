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
    measure(closedEyes, now);
    const bool eyesClosed = closedEyes > 0;
    if (eyesClosed != closed_)
    {
        if (!changeSince_)
            changeSince_ = now;
        if (now - *changeSince_ >= kSettle)
            changeTo(eyesClosed, *changeSince_);
        return Command::None;
    }
    changeSince_.reset();

    if (closed_ || count_ == 0 || now - openedAt_ < rules_.gap)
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
    closedEyes_ = 0;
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

// One eye often leads or lags by a frame in a blink, so a single frame with one
// shut eye adds nothing.
void WinkCounter::measure(int closedEyes, Clock::time_point now)
{
    if (closedEyes_ == 0 && !closed_)
        alone_ = together_ = {};
    else if (closedEyes_ == kBothEyes)
        together_ += now - updatedAt_;
    else if (closedEyes_ == 1 && closedEyes == 1)
        alone_ += now - updatedAt_;
    closedEyes_ = closedEyes;
    updatedAt_ = now;
}

void WinkCounter::changeTo(bool closed, Clock::time_point at)
{
    closed_ = closed;
    changeSince_.reset();
    if (closed)
    {
        closedAt_ = at;
        return;
    }

    // Opening the eyes ends a wink, unless they were shut long enough to be
    // resting. A natural blink in between leaves the count as it was, and does not
    // hold up the command where blinks never count.
    const Clock::duration length = at - closedAt_;
    if (length > rules_.longest)
        count_ = 0;
    else if (counts(length))
        ++count_;
    else if (!rules_.countBlinks)
        return;
    openedAt_ = at;
}

bool WinkCounter::counts(Clock::duration length) const
{
    if (rules_.countBlinks)
        return together_ == Clock::duration::zero() || length >= rules_.shortestBlink;
    // The other eye may squeeze shut for a part of the wink.
    return alone_ > together_;
}

} // namespace libero
