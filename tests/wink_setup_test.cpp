#include "core/wink_setup.hpp"

#include <gtest/gtest.h>

#include <optional>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

using Openness = std::optional<PerEye<double>>;

const Openness kOpen = PerEye<double>{1.0, 1.0};
const Openness kNoFace;

Openness both(double openness)
{
    return PerEye<double>{openness, openness};
}

// Feeds how open each eye is as a 50 fps camera would.
class WinkSetupTest : public ::testing::Test
{
  protected:
    void feed(const Openness& openness, Clock::duration duration)
    {
        for (const auto end = now_ + duration; now_ < end; now_ += 20ms)
            setup_.update(openness, now_);
    }

    // The left eye winks while the right one stays at `other`.
    void wink(double lowest = 0.3, Clock::duration length = 200ms, Clock::duration gap = 400ms,
              double other = 1.0)
    {
        feed(PerEye<double>{lowest, other}, length);
        feed(kOpen, gap);
    }

    void blink(double lowest, Clock::duration length) { wink(lowest, length, 400ms, lowest); }

    // Three quick winks that leave the setup asking to look down.
    void winkThrice(double lowest = 0.2)
    {
        feed(kOpen, 1s);
        for (int i = 0; i < WinkSetup::kWinks; ++i)
            wink(lowest);
    }

    WinkSetup setup_;
    Clock::time_point now_{};
};

TEST_F(WinkSetupTest, AsksToLookDownAfterThreeWinks)
{
    feed(kOpen, 1s);
    wink();
    wink();
    EXPECT_EQ(setup_.step(), WinkSetup::Step::Winks);
    wink();
    EXPECT_EQ(setup_.step(), WinkSetup::Step::LookDown);
    EXPECT_EQ(setup_.winks(), 3);

    feed(both(0.6), 2s);
    EXPECT_FALSE(setup_.finished());
    feed(both(0.6), 1s);
    EXPECT_TRUE(setup_.finished());
}

TEST_F(WinkSetupTest, LookingDownStaysAboveTheCloseRatio)
{
    winkThrice(0.2);
    feed(both(0.6), 3s);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.4);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.5);
}

TEST_F(WinkSetupTest, WinksComeFirstWhenLookingDownNearlyShutsTheEyes)
{
    winkThrice(0.2);
    feed(both(0.25), 3s);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.6);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.8);
}

TEST_F(WinkSetupTest, WinksWithOneEyeTurnBlinksOff)
{
    winkThrice();
    EXPECT_FALSE(setup_.fitted({}).winks.countBlinks);
}

TEST_F(WinkSetupTest, BlinksSetHowLongABlinkMustLast)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        blink(0.2, 300ms);
    const Settings fitted = setup_.fitted({});
    EXPECT_TRUE(fitted.winks.countBlinks);
    EXPECT_EQ(fitted.winks.shortestBlink, 150ms);
}

TEST_F(WinkSetupTest, NaturalBlinksAreNoWinks)
{
    feed(kOpen, 1s);
    blink(0.1, 140ms);
    feed(kOpen, 2s);
    EXPECT_EQ(setup_.winks(), 0);

    wink();
    blink(0.1, 140ms);
    wink();
    EXPECT_EQ(setup_.step(), WinkSetup::Step::Winks);
    wink();
    EXPECT_EQ(setup_.step(), WinkSetup::Step::LookDown);
    EXPECT_FALSE(setup_.fitted({}).winks.countBlinks);
}

TEST_F(WinkSetupTest, OnlyARowOfBlinksIsMeant)
{
    feed(kOpen, 1s);
    for (int i = 0; i < 5; ++i)
    {
        blink(0.1, 200ms);
        feed(kOpen, 2s);
    }
    blink(0.1, 200ms);
    blink(0.1, 200ms);
    EXPECT_EQ(setup_.winks(), 2);
    feed(kOpen, 30s);
    EXPECT_TRUE(setup_.finished());
    EXPECT_EQ(setup_.winks(), 0);
    EXPECT_EQ(setup_.fitted({}), Settings{});
}

TEST_F(WinkSetupTest, BlinksTooQuickToCountLaterDoNotCountHere)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        blink(0.1, 80ms);
    EXPECT_EQ(setup_.winks(), 0);

    for (int i = 0; i < WinkSetup::kWinks; ++i)
        blink(0.1, 120ms);
    EXPECT_EQ(setup_.fitted({}).winks.shortestBlink, 100ms);
}

TEST_F(WinkSetupTest, AMissedFrameDoesNotEndARowOfBlinks)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
    {
        blink(0.1, 200ms);
        feed(kNoFace, 40ms);
    }
    EXPECT_EQ(setup_.step(), WinkSetup::Step::LookDown);
}

TEST_F(WinkSetupTest, KeepsBlinksWhenTheOtherEyeNarrows)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.2, 200ms, 400ms, 0.75);
    const Settings fitted = setup_.fitted({});
    EXPECT_TRUE(fitted.winks.countBlinks);
    EXPECT_EQ(fitted.winks.shortestBlink, Settings{}.winks.shortestBlink);
}

TEST_F(WinkSetupTest, PlacesTheRatiosBetweenWinksAndOpenEyes)
{
    feed(kOpen, 1s);
    wink(0.2);
    wink(0.4);
    wink(0.3);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.7);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.85);
}

TEST_F(WinkSetupTest, CatchesShallowWinksWithinLimits)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.69);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.8);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.9);
}

TEST_F(WinkSetupTest, FitsTheWinkTimesToSlowWinks)
{
    feed(kOpen, 1s);
    wink(0.3, 700ms, 800ms);
    wink(0.3, 600ms, 900ms);
    wink(0.3, 600ms, 900ms);
    const Settings fitted = setup_.fitted({});
    EXPECT_EQ(fitted.winks.gap, 1350ms);
    EXPECT_EQ(fitted.winks.longest, 1400ms);
}

TEST_F(WinkSetupTest, KeepsTheUsualTimesForQuickWinks)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.3, 100ms, 200ms);
    const Settings fitted = setup_.fitted({});
    EXPECT_EQ(fitted.winks.gap, 700ms);
    EXPECT_EQ(fitted.winks.longest, 1000ms);
}

TEST_F(WinkSetupTest, NarrowedEyesAndRestsAreNoWinks)
{
    feed(kOpen, 1s);
    wink(0.75);
    wink(0.1, 3s);
    EXPECT_EQ(setup_.winks(), 0);
}

TEST_F(WinkSetupTest, APauseBetweenWinksIsNoGap)
{
    feed(kOpen, 1s);
    wink(0.3, 200ms, 5s);
    wink(0.3, 200ms, 400ms);
    wink();
    EXPECT_EQ(setup_.fitted({}).winks.gap, 700ms);
}

TEST_F(WinkSetupTest, GivesUpAfterHalfAMinuteWithAFace)
{
    feed(kNoFace, 1min);
    EXPECT_FALSE(setup_.finished());
    feed(kOpen, 31s);
    EXPECT_TRUE(setup_.finished());
    EXPECT_EQ(setup_.winks(), 0);
    EXPECT_EQ(setup_.fitted({}), Settings{});
}

TEST_F(WinkSetupTest, DropsAWinkTheFaceLeftDuring)
{
    feed(kOpen, 1s);
    feed(PerEye<double>{0.3, 1.0}, 100ms);
    feed(kNoFace, 100ms);
    feed(kOpen, 400ms);
    EXPECT_EQ(setup_.winks(), 0);
}

TEST_F(WinkSetupTest, FittedSettingsPassTheChecks)
{
    feed(kOpen, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.0, 2s, 2s);
    EXPECT_NO_THROW(checkSettings(setup_.fitted({})));
}

} // namespace
} // namespace libero
