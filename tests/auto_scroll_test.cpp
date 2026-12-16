#include "core/auto_scroll.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class AutoScrollTest : public ::testing::Test
{
  protected:
    AutoScrollTest() { autoScroll_.restart(); }

    // Calls advance at 30 fps for `duration` and adds up the units it returns.
    int moved(Clock::duration duration, bool watching = true)
    {
        int units = 0;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            const int move = autoScroll_.advance(watching, now_);
            largestMove_ = std::max(largestMove_, move);
            units += move;
        }
        return units;
    }

    AutoScroll autoScroll_{1s, false};
    Clock::time_point now_{};
    int largestMove_ = 0;
};

TEST_F(AutoScrollTest, StepsOncePerInterval)
{
    EXPECT_EQ(moved(990ms), 0);
    EXPECT_EQ(moved(3s), 3 * kUnitsPerStep);
    EXPECT_EQ(largestMove_, kUnitsPerStep);
}

TEST_F(AutoScrollTest, WaitsWhileTheUserIsNotWatching)
{
    EXPECT_EQ(moved(900ms), 0);
    EXPECT_EQ(moved(5s, false), 0);
    EXPECT_EQ(moved(200ms), kUnitsPerStep);
}

TEST_F(AutoScrollTest, AStalledCameraCountsAsOneLongFrame)
{
    EXPECT_EQ(autoScroll_.advance(true, now_), 0);
    now_ += 10s;
    EXPECT_EQ(autoScroll_.advance(true, now_), 0);
    EXPECT_EQ(moved(600ms), kUnitsPerStep);
}

TEST_F(AutoScrollTest, RestartTimesTheFirstStepAgain)
{
    moved(900ms);
    autoScroll_.restart();
    EXPECT_EQ(moved(900ms), 0);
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

// Fifty seconds towards a step of a minute are most of a step, not fifty steps
// of a second.
TEST_F(AutoScrollTest, AShorterIntervalDoesNotCatchUpAtOnce)
{
    autoScroll_ = AutoScroll(60s, false);
    autoScroll_.restart();
    EXPECT_EQ(moved(50s), 0);

    autoScroll_.configure(1s, false);
    EXPECT_EQ(moved(100ms), 0);
    EXPECT_EQ(moved(5s), 5 * kUnitsPerStep);
}

TEST_F(AutoScrollTest, NewSettingsKeepAPaceSetByWinks)
{
    autoScroll_.faster();
    autoScroll_.configure(1s, false);
    EXPECT_EQ(autoScroll_.interval(), 800ms);

    autoScroll_.configure(2s, false);
    EXPECT_EQ(autoScroll_.interval(), 2s);
}

class SmoothAutoScrollTest : public AutoScrollTest
{
  protected:
    SmoothAutoScrollTest()
    {
        autoScroll_ = AutoScroll(1s, true);
        autoScroll_.restart();
    }
};

TEST_F(SmoothAutoScrollTest, SpreadsEachStepOverItsInterval)
{
    // 90 frames of 33 ms follow the first: 2.97 s.
    EXPECT_EQ(moved(3s), 356);
    EXPECT_LE(largestMove_, 4);
}

TEST_F(SmoothAutoScrollTest, WaitsWhileTheUserIsNotWatching)
{
    moved(500ms);
    EXPECT_EQ(moved(5s, false), 0);
}

TEST(AutoScrollPaceTest, StaysInRange)
{
    AutoScroll fast(600ms, false);
    fast.faster();
    EXPECT_EQ(fast.interval(), kShortestAutoScrollInterval);

    AutoScroll slow(kLongestAutoScrollInterval, false);
    slow.slower();
    EXPECT_EQ(slow.interval(), kLongestAutoScrollInterval);
}

} // namespace
} // namespace libero
