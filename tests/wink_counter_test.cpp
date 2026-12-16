#include "core/wink_counter.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace libero
{
namespace
{

using namespace std::chrono_literals;
using Commands = std::vector<Command>;

class WinkCounterTest : public ::testing::Test
{
  protected:
    // Feeds one eye state at 30 fps for `duration` and collects the commands produced.
    Commands feed(bool eyesClosed, Clock::duration duration)
    {
        Commands commands;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            if (const Command command = counter_.update(eyesClosed, now_); command != Command::None)
                commands.push_back(command);
        }
        return commands;
    }

    void wink(int times = 1)
    {
        for (int i = 0; i < times; ++i)
        {
            feed(true, 250ms);
            feed(false, 250ms);
        }
    }

    // Keeps the eyes open long enough for the count to run.
    Commands keepOpen() { return feed(false, 1s); }

    WinkCounter counter_;
    Clock::time_point now_{};
};

TEST_F(WinkCounterTest, SingleBlinkDoesNothing)
{
    wink();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, TwoWinksScrollDown)
{
    wink(2);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, ThreeWinksScrollUp)
{
    wink(3);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollUp});
}

TEST_F(WinkCounterTest, FourWinksPauseAndResume)
{
    wink(4);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});
    EXPECT_TRUE(counter_.paused());

    wink(2);
    EXPECT_EQ(keepOpen(), Commands{});

    wink(4);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});
    EXPECT_FALSE(counter_.paused());
}

TEST_F(WinkCounterTest, FiveWinksStartAndStopScrollingOnItsOwn)
{
    wink(5);
    EXPECT_EQ(keepOpen(), Commands{Command::ToggleAutoScroll});
    EXPECT_TRUE(counter_.autoScrolling());

    wink(5);
    EXPECT_EQ(keepOpen(), Commands{Command::ToggleAutoScroll});
    EXPECT_FALSE(counter_.autoScrolling());
}

TEST_F(WinkCounterTest, ScrollCountsSetThePaceWhileScrollingOnItsOwn)
{
    wink(5);
    keepOpen();

    wink(2);
    EXPECT_EQ(keepOpen(), Commands{Command::Faster});
    wink(3);
    EXPECT_EQ(keepOpen(), Commands{Command::Slower});
}

TEST_F(WinkCounterTest, PauseEndsScrollingOnItsOwn)
{
    wink(5);
    keepOpen();
    wink(4);
    keepOpen();
    EXPECT_FALSE(counter_.autoScrolling());

    wink(5);
    EXPECT_EQ(keepOpen(), Commands{});
    wink(4);
    keepOpen();
    EXPECT_FALSE(counter_.autoScrolling());
}

TEST_F(WinkCounterTest, TooManyWinksDoNothing)
{
    wink(6);
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, RunsOnceTheEyesStayOpen)
{
    wink(2);
    EXPECT_EQ(counter_.count(), 2);
    EXPECT_EQ(counter_.pending(), Command::ScrollDown);

    EXPECT_EQ(feed(false, 300ms), Commands{});
    EXPECT_EQ(feed(false, 300ms), Commands{Command::ScrollDown});
    EXPECT_EQ(counter_.count(), 0);
}

TEST_F(WinkCounterTest, SlowWinksAreCountedApart)
{
    wink();
    feed(false, 1s);
    wink();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, LongClosureDropsTheCount)
{
    wink(2);
    feed(true, 2s);
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, IgnoresAOneFrameClosure)
{
    wink();
    feed(true, 33ms);
    feed(false, 200ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, OneFrameOpeningDoesNotSplitAWink)
{
    feed(true, 200ms);
    feed(false, 33ms);
    feed(true, 200ms);
    feed(false, 250ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, CancelDropsTheCount)
{
    wink(2);
    counter_.cancel();
    EXPECT_EQ(keepOpen(), Commands{});
}

} // namespace
} // namespace libero
