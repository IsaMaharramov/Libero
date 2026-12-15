#include "core/hold_gesture.hpp"

namespace libero
{

HoldGesture::HoldGesture(HoldTimings timings) : timings_(timings) {}

Command HoldGesture::update(bool eyesClosed, Clock::time_point now)
{
    if (eyesClosed)
    {
        if (!closedSince_)
            closedSince_ = now;
        openSince_.reset();
        armed_ = commandAfter(now - *closedSince_);
        return Command::None;
    }

    if (!closedSince_)
        return Command::None;
    if (!openSince_)
        openSince_ = now;
    if (now - *openSince_ < timings_.release)
        return Command::None;

    const Command command = armed_;
    cancel();
    if (command == Command::TogglePause)
        paused_ = !paused_;
    return command;
}

void HoldGesture::cancel()
{
    armed_ = Command::None;
    closedSince_.reset();
    openSince_.reset();
}

HoldGesture::Clock::duration HoldGesture::held(Clock::time_point now) const
{
    return closedSince_ ? now - *closedSince_ : Clock::duration::zero();
}

Command HoldGesture::commandAfter(Clock::duration held) const
{
    if (held >= timings_.cancel)
        return Command::None;
    if (held >= timings_.togglePause)
        return Command::TogglePause;
    if (paused_)
        return Command::None;
    if (held >= timings_.scrollUp)
        return Command::ScrollUp;
    if (held >= timings_.scrollDown)
        return Command::ScrollDown;
    return Command::None;
}

} // namespace libero
