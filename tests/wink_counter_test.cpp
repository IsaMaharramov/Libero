#include "core/wink_counter.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

namespace libero
{
namespace
{

using namespace std::chrono_literals;
using Commands = std::vector<Command>;

// How many eyes are closed.
constexpr int kOpen = 0;
constexpr int kWink = 1;
constexpr int kBlink = 2;

class WinkCounterTest : public ::testing::Test
{
  protected:
    // Feeds one eye state at 30 fps for `duration` and collects the commands produced.
    Commands feed(int closedEyes, Clock::duration duration)
    {
        Commands commands;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            if (const Command command = counter_.update(closedEyes, now_); command != Command::None)
                commands.push_back(command);
        }
        return commands;
    }

    void wink(int times = 1)
    {
        for (int i = 0; i < times; ++i)
        {
            feed(kWink, 250ms);
            feed(kOpen, 250ms);
        }
    }

    // Keeps the eyes open long enough for the count to run.
    Commands keepOpen() { return feed(kOpen, 1s); }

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

// Six belongs to a key rule, which has no keys until the user sets some.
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

    EXPECT_EQ(feed(kOpen, 300ms), Commands{});
    EXPECT_EQ(feed(kOpen, 300ms), Commands{Command::ScrollDown});
    EXPECT_EQ(counter_.count(), 0);
}

TEST_F(WinkCounterTest, SlowWinksAreCountedApart)
{
    wink();
    feed(kOpen, 1s);
    wink();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, LongClosureDropsTheCount)
{
    wink(2);
    feed(kWink, 2s);
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, IgnoresAOneFrameClosure)
{
    wink();
    feed(kWink, 33ms);
    feed(kOpen, 200ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, OneFrameOpeningDoesNotSplitAWink)
{
    feed(kWink, 200ms);
    feed(kOpen, 33ms);
    feed(kWink, 200ms);
    feed(kOpen, 250ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, QuickBlinksAreNotCounted)
{
    wink();
    feed(kBlink, 99ms);
    feed(kOpen, 250ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, LongerBlinksCount)
{
    feed(kBlink, 250ms);
    feed(kOpen, 250ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, QuickWinksCount)
{
    for (int i = 0; i < 2; ++i)
    {
        feed(kWink, 99ms);
        feed(kOpen, 250ms);
    }
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, AWinkTheOtherEyeJoinsIsABlink)
{
    feed(kWink, 33ms);
    feed(kBlink, 66ms);
    feed(kOpen, 250ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, WithoutBlinksOnlyWinksCount)
{
    counter_ = WinkCounter({.countBlinks = false});
    wink();
    feed(kBlink, 150ms);
    feed(kOpen, 100ms);
    wink();
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, AWinkTheOtherEyeJoinsForAMomentStaysOne)
{
    for (const auto together : {33ms, 70ms, 150ms})
    {
        counter_ = WinkCounter({.countBlinks = false});
        for (int i = 0; i < 2; ++i)
        {
            feed(kWink, 100ms);
            feed(kBlink, together);
            feed(kWink, 100ms);
            feed(kOpen, 250ms);
        }
        EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown}) << together.count() << " ms";
    }
}

TEST_F(WinkCounterTest, ABlinkWithOneEyeAheadIsNoWink)
{
    counter_ = WinkCounter({.countBlinks = false});
    for (const auto together : {33ms, 150ms})
    {
        for (int i = 0; i < 2; ++i)
        {
            feed(kWink, 33ms);
            feed(kBlink, together);
            feed(kWink, 33ms);
            feed(kOpen, 250ms);
        }
        EXPECT_EQ(counter_.count(), 0);
    }
}

TEST_F(WinkCounterTest, BlinksThatNeverCountDoNotHoldUpACommand)
{
    counter_ = WinkCounter({.countBlinks = false});
    wink(2);
    feed(kOpen, 200ms);
    feed(kBlink, 150ms);
    EXPECT_EQ(feed(kOpen, 250ms), Commands{Command::ScrollDown});
}

TEST_F(WinkCounterTest, CancelDropsTheCount)
{
    wink(2);
    counter_.cancel();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinkCounterTest, KeyRulesPressTheirKeys)
{
    WinkRules rules;
    rules.keyRules[1] = {7, "space"};
    counter_ = WinkCounter(rules);
    wink(7);
    EXPECT_EQ(keepOpen(), Commands{Command::PressKey2});
    EXPECT_EQ(keyRuleOf(Command::PressKey2), 1u);
    EXPECT_EQ(keyRuleOf(Command::ScrollDown), std::nullopt);
}

TEST_F(WinkCounterTest, KeyRulesWorkWhileAutoScrollingButNotPaused)
{
    WinkRules rules;
    rules.keyRules[0] = {6, "f5"};
    counter_ = WinkCounter(rules);
    wink(5);
    keepOpen();
    wink(6);
    EXPECT_EQ(keepOpen(), Commands{Command::PressKey1});

    wink(4);
    keepOpen();
    wink(6);
    EXPECT_EQ(keepOpen(), Commands{});
}

} // namespace
} // namespace libero
