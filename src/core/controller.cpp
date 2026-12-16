#include "core/controller.hpp"

#include <algorithm>
#include <chrono>
#include <utility>

namespace libero
{
namespace
{

// The face detector misses the odd frame, so only a longer absence drops the count.
constexpr auto kFaceLostTimeout = std::chrono::seconds(1);

// Page Down has no part of a page to give, so only the wheel scrolls smoothly.
bool smoothAutoScroll(const Settings& settings)
{
    return settings.smoothAutoScroll && !settings.scrollByPage;
}

} // namespace

Controller::Controller(const Settings& settings)
    : eyes_(settings.eyes), winks_(settings.winks),
      autoScroll_(settings.autoScrollInterval, smoothAutoScroll(settings)), countBlinks_(settings.countBlinks)
{
}

void Controller::configure(const Settings& settings)
{
    eyes_.setThresholds(settings.eyes);
    winks_.setRules(settings.winks);
    autoScroll_.configure(settings.autoScrollInterval, smoothAutoScroll(settings));
    countBlinks_ = settings.countBlinks;
}

Command Controller::update(const std::optional<PerEye<double>>& ears, Clock::time_point now)
{
    const bool tracking = readEyes(ears, now);
    if (setup_)
    {
        const double openness = std::min(eyes_.openness(0), eyes_.openness(1));
        setup_->update(tracking ? std::optional(openness) : std::nullopt, now);
        autoScrollMove_ = 0;
        return Command::None;
    }

    const Command command = tracking ? winks_.update(eyesClosed(), now) : Command::None;
    if (command == Command::ToggleAutoScroll)
        autoScroll_.restart();
    else if (command == Command::Faster)
        autoScroll_.faster();
    else if (command == Command::Slower)
        autoScroll_.slower();

    // Scrolling on its own waits while the user looks away or rests both eyes.
    const bool watching = tracking && eyes_.closedCount() < static_cast<int>(kEyeCount);
    autoScrollMove_ = winks_.autoScrolling() ? autoScroll_.advance(watching, now) : 0;
    return command;
}

void Controller::startSetup()
{
    setup_.emplace();
    winks_.cancel();
}

std::optional<WinkSetup> Controller::takeFinishedSetup()
{
    if (!setup_ || !setup_->finished())
        return std::nullopt;
    // The winks of the setup started no count, so counting starts afresh.
    winks_.cancel();
    return std::exchange(setup_, std::nullopt);
}

bool Controller::readEyes(const std::optional<PerEye<double>>& ears, Clock::time_point now)
{
    if (!ears)
    {
        if (now - lastFaceSeen_ > kFaceLostTimeout)
            winks_.cancel();
        return false;
    }
    lastFaceSeen_ = now;
    eyes_.update(*ears, now);
    return eyes_.calibrated();
}

// Natural blinks close both eyes at once, so without blinks only a wink counts.
bool Controller::eyesClosed() const
{
    const int closed = eyes_.closedCount();
    return countBlinks_ ? closed > 0 : closed == 1;
}

} // namespace libero
