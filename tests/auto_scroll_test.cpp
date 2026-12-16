#include "core/auto_scroll.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class AutoScrollTest : public ::testing::Test
{
  protected:
    AutoScrollTest() { autoScroll_.restart(); }

    // Calls advance at 30 fps for `duration` and counts the steps that fall due.
    int steps(Clock::duration duration, bool watching = true)
    {
        int count = 0;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
            count += autoScroll_.advance(watching, now_) ? 1 : 0;
        return count;
    }

    AutoScroll autoScroll_{1s};
    Clock::time_point now_{};
};

TEST_F(AutoScrollTest, StepsOncePerInterval)
{
    EXPECT_EQ(steps(990ms), 0);
    EXPECT_EQ(steps(3s), 3);
}

TEST_F(AutoScrollTest, WaitsWhileTheUserIsNotWatching)
{
    EXPECT_EQ(steps(900ms), 0);
    EXPECT_EQ(steps(5s, false), 0);
    EXPECT_EQ(steps(200ms), 1);
}

TEST_F(AutoScrollTest, AStalledCameraCountsAsOneLongFrame)
{
    EXPECT_FALSE(autoScroll_.advance(true, now_));
    now_ += 10s;
    EXPECT_FALSE(autoScroll_.advance(true, now_));
    EXPECT_EQ(steps(600ms), 1);
}

TEST_F(AutoScrollTest, RestartTimesTheFirstStepAgain)
{
    steps(900ms);
    autoScroll_.restart();
    EXPECT_EQ(steps(900ms), 0);
}

TEST_F(AutoScrollTest, WinksChangeThePace)
{
    autoScroll_.faster();
    EXPECT_EQ(autoScroll_.interval(), 800ms);
    autoScroll_.faster();
    EXPECT_EQ(autoScroll_.interval(), 640ms);
    autoScroll_.slower();
    EXPECT_EQ(autoScroll_.interval(), 800ms);
}

TEST_F(AutoScrollTest, NewSettingsKeepAPaceSetByWinks)
{
    autoScroll_.faster();
    autoScroll_.configure(1s);
    EXPECT_EQ(autoScroll_.interval(), 800ms);

    autoScroll_.configure(2s);
    EXPECT_EQ(autoScroll_.interval(), 2s);
}

TEST(AutoScrollPaceTest, StaysInRange)
{
    AutoScroll fast(600ms);
    fast.faster();
    EXPECT_EQ(fast.interval(), kShortestAutoScrollInterval);

    AutoScroll slow(kLongestAutoScrollInterval);
    slow.slower();
    EXPECT_EQ(slow.interval(), kLongestAutoScrollInterval);
}

} // namespace
} // namespace libero
