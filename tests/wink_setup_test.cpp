#include "core/wink_setup.hpp"

#include <gtest/gtest.h>

#include <optional>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

// Feeds the openness of the more closed eye as a 50 fps camera would.
class WinkSetupTest : public ::testing::Test
{
  protected:
    void feed(std::optional<double> openness, Clock::duration duration)
    {
        for (const auto end = now_ + duration; now_ < end; now_ += 20ms)
            setup_.update(openness, now_);
    }

    void wink(double lowest = 0.3, Clock::duration length = 200ms, Clock::duration gap = 400ms)
    {
        feed(lowest, length);
        feed(1.0, gap);
    }

    WinkSetup setup_;
    Clock::time_point now_{};
};

TEST_F(WinkSetupTest, FinishesAfterThreeWinks)
{
    feed(1.0, 1s);
    wink();
    wink();
    EXPECT_FALSE(setup_.finished());
    wink();
    EXPECT_TRUE(setup_.finished());
    EXPECT_EQ(setup_.winks(), 3);
}

TEST_F(WinkSetupTest, PlacesTheRatiosBetweenWinksAndOpenEyes)
{
    feed(1.0, 1s);
    wink(0.2);
    wink(0.4);
    wink(0.3);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.7);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.85);
}

TEST_F(WinkSetupTest, CatchesShallowWinksWithinLimits)
{
    feed(1.0, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.69);
    const Settings fitted = setup_.fitted({});
    EXPECT_DOUBLE_EQ(fitted.eyes.closeRatio, 0.8);
    EXPECT_DOUBLE_EQ(fitted.eyes.openRatio, 0.9);
}

TEST_F(WinkSetupTest, FitsTheWinkTimesToSlowWinks)
{
    feed(1.0, 1s);
    wink(0.3, 700ms, 800ms);
    wink(0.3, 600ms, 900ms);
    wink(0.3, 600ms, 900ms);
    const Settings fitted = setup_.fitted({});
    EXPECT_EQ(fitted.winks.gap, 1350ms);
    EXPECT_EQ(fitted.winks.longest, 1400ms);
}

TEST_F(WinkSetupTest, KeepsTheUsualTimesForQuickWinks)
{
    feed(1.0, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.3, 100ms, 200ms);
    const Settings fitted = setup_.fitted({});
    EXPECT_EQ(fitted.winks.gap, 700ms);
    EXPECT_EQ(fitted.winks.longest, 1000ms);
}

TEST_F(WinkSetupTest, NarrowedEyesAndRestsAreNoWinks)
{
    feed(1.0, 1s);
    wink(0.75);
    wink(0.1, 3s);
    EXPECT_EQ(setup_.winks(), 0);
}

TEST_F(WinkSetupTest, APauseBetweenWinksIsNoGap)
{
    feed(1.0, 1s);
    wink(0.3, 200ms, 5s);
    wink(0.3, 200ms, 400ms);
    wink();
    EXPECT_EQ(setup_.fitted({}).winks.gap, 700ms);
}

TEST_F(WinkSetupTest, GivesUpAfterHalfAMinuteWithAFace)
{
    feed(std::nullopt, 1min);
    EXPECT_FALSE(setup_.finished());
    feed(1.0, 31s);
    EXPECT_TRUE(setup_.finished());
    EXPECT_EQ(setup_.winks(), 0);
    EXPECT_EQ(setup_.fitted({}), Settings{});
}

TEST_F(WinkSetupTest, DropsAWinkTheFaceLeftDuring)
{
    feed(1.0, 1s);
    feed(0.3, 100ms);
    feed(std::nullopt, 100ms);
    feed(1.0, 400ms);
    EXPECT_EQ(setup_.winks(), 0);
}

TEST_F(WinkSetupTest, FittedSettingsPassTheChecks)
{
    feed(1.0, 1s);
    for (int i = 0; i < WinkSetup::kWinks; ++i)
        wink(0.0, 2s, 2s);
    EXPECT_NO_THROW(checkSettings(setup_.fitted({})));
}

} // namespace
} // namespace libero
