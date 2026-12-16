#include "core/wink_counter.hpp"

namespace libero
{
namespace
{

// A change of eye state has to last this long to count, so one mismeasured frame
// neither adds a wink nor splits one in two.
constexpr std::chrono::milliseconds kSettle{60};

} // namespace

WinkCounter::WinkCounter(WinkRules rules) : rules_(rules) {}

Command WinkCounter::update(bool eyesClosed, Clock::time_point now)
{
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
    return Command::None;
}

void WinkCounter::changeTo(bool closed, Clock::time_point at)
{
    // Opening the eyes ends a wink, unless they were shut long enough to be resting.
    if (closed_)
        count_ = at - changedAt_ <= rules_.longest ? count_ + 1 : 0;
    closed_ = closed;
    changedAt_ = at;
    changeSince_.reset();
}

} // namespace libero
