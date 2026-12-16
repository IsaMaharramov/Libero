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
    : eyes_(settings.eyes), winks_(settings.winks), autoScroll_(settings.autoScrollInterval),
      countBlinks_(settings.countBlinks)
{
}

void Controller::configure(const Settings& settings)
{
    eyes_.setThresholds(settings.eyes);
    winks_.setRules(settings.winks);
    autoScroll_.configure(settings.autoScrollInterval);
    countBlinks_ = settings.countBlinks;
}

Command Controller::update(const std::optional<PerEye<double>>& ears, Clock::time_point now)
{
    const Command command = readWinks(ears, now);
    if (command == Command::ToggleAutoScroll)
        autoScroll_.restart();
    else if (command == Command::Faster)
        autoScroll_.faster();
    else if (command == Command::Slower)
        autoScroll_.slower();

    // Scrolling on its own waits while the user looks away or rests both eyes.
    const bool watching = ears && eyes_.calibrated() && eyes_.closedCount() < static_cast<int>(kEyeCount);
    autoScrollStepDue_ = winks_.autoScrolling() && autoScroll_.advance(watching, now);
    return command;
}

Command Controller::readWinks(const std::optional<PerEye<double>>& ears, Clock::time_point now)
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
