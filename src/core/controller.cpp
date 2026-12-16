#include "core/controller.hpp"

#include <chrono>

namespace libero
{
namespace
{

// The face detector misses the odd frame, so only a longer absence drops the count.
constexpr auto kFaceLostTimeout = std::chrono::seconds(1);

} // namespace

Controller::Controller(const Settings& settings)
    : eyes_(settings.eyes), winks_(settings.winks), countBlinks_(settings.countBlinks)
{
}

void Controller::configure(const Settings& settings)
{
    eyes_.setThresholds(settings.eyes);
    winks_.setRules(settings.winks);
    countBlinks_ = settings.countBlinks;
}

Command Controller::update(const std::optional<PerEye<double>>& ears, Clock::time_point now)
{
    if (!ears)
    {
        if (now - lastFaceSeen_ > kFaceLostTimeout)
            winks_.cancel();
        return Command::None;
    }
    lastFaceSeen_ = now;

    eyes_.update(*ears, now);
    if (!eyes_.calibrated())
        return Command::None;
    return winks_.update(eyesClosed(), now);
}

// Natural blinks close both eyes at once, so without blinks only a wink counts.
bool Controller::eyesClosed() const
{
    const int closed = eyes_.closedCount();
    return countBlinks_ ? closed > 0 : closed == 1;
}

} // namespace libero
