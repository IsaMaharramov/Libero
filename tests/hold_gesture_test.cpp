#include "core/hold_gesture.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace libero
{
namespace
{

using namespace std::chrono_literals;
using Commands = std::vector<Command>;

class HoldGestureTest : public ::testing::Test
{
  protected:
    // Feeds one eye state at 30 fps for `duration` and collects the commands produced.
    Commands feed(bool eyesClosed, HoldGesture::Clock::duration duration)
    {
        Commands commands;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            if (const Command command = gesture_.update(eyesClosed, now_); command != Command::None)
                commands.push_back(command);
        }
        return commands;
    }

    Commands hold(HoldGesture::Clock::duration duration)
    {
        feed(true, duration);
        return feed(false, 500ms);
    }

    HoldGesture gesture_;
    HoldGesture::Clock::time_point now_{};
};

TEST_F(HoldGestureTest, IgnoresNormalBlinks)
{
    EXPECT_EQ(hold(300ms), Commands{});
}

TEST_F(HoldGestureTest, ShortHoldScrollsDown)
{
    EXPECT_EQ(hold(1500ms), Commands{Command::ScrollDown});
}

TEST_F(HoldGestureTest, LongerHoldScrollsUp)
{
    EXPECT_EQ(hold(3s), Commands{Command::ScrollUp});
}

TEST_F(HoldGestureTest, LongHoldPauses)
{
    EXPECT_EQ(hold(5s), Commands{Command::TogglePause});
    EXPECT_TRUE(gesture_.paused());
}

TEST_F(HoldGestureTest, HoldPastCancelDoesNothing)
{
    EXPECT_EQ(hold(10s), Commands{});
}

TEST_F(HoldGestureTest, ArmsCommandsWhileEyesStayClosed)
{
    feed(true, 1500ms);
    EXPECT_EQ(gesture_.armed(), Command::ScrollDown);
    feed(true, 1500ms);
    EXPECT_EQ(gesture_.armed(), Command::ScrollUp);
}

TEST_F(HoldGestureTest, BriefOpeningDoesNotEndHold)
{
    feed(true, 2s);
    feed(false, 33ms);
    feed(true, 1s);
    EXPECT_EQ(feed(false, 500ms), Commands{Command::ScrollUp});
}

TEST_F(HoldGestureTest, PausedIgnoresScrollHolds)
{
    hold(5s);
    EXPECT_EQ(hold(1500ms), Commands{});
    EXPECT_EQ(hold(3s), Commands{});
}

TEST_F(HoldGestureTest, LongHoldResumes)
{
    hold(5s);
    EXPECT_EQ(hold(5s), Commands{Command::TogglePause});
    EXPECT_FALSE(gesture_.paused());
}

TEST_F(HoldGestureTest, CancelDropsTheHold)
{
    feed(true, 1500ms);
    gesture_.cancel();
    EXPECT_EQ(feed(false, 500ms), Commands{});
}

} // namespace
} // namespace libero
