#include "core/controller.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

namespace libero
{
namespace
{

using namespace std::chrono_literals;
using Commands = std::vector<Command>;
using Ears = std::optional<PerEye<double>>;

const Ears kOpen = PerEye<double>{0.30, 0.30};
const Ears kLeftWink = PerEye<double>{0.05, 0.30};
const Ears kRightWink = PerEye<double>{0.30, 0.05};
const Ears kBlink = PerEye<double>{0.05, 0.05};
const Ears kNoFace;

// Feeds eye aspect ratios as a 30 fps camera would, starting with calibration.
class ControllerTest : public ::testing::Test
{
  protected:
    void SetUp() override { feed(kOpen, 2s); }

    // Feeds the same ratios for `duration`, collects the commands produced and
    // adds up how far scrolling on its own moves.
    Commands feed(const Ears& ears, Clock::duration duration)
    {
        Commands commands;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            if (const Command command = controller_.update(ears, now_); command != Command::None)
                commands.push_back(command);
            moved_ += controller_.autoScrollMove();
        }
        return commands;
    }

    void wink(const Ears& closed, int times = 1)
    {
        for (int i = 0; i < times; ++i)
        {
            feed(closed, 250ms);
            feed(kOpen, 250ms);
        }
    }

    // Long enough to count, unless shorter.
    void blink(Clock::duration length = 150ms)
    {
        feed(kBlink, length);
        feed(kOpen, 100ms);
    }

    Commands keepOpen() { return feed(kOpen, 1s); }

    Controller controller_{Settings{}};
    Clock::time_point now_{};
    int moved_ = 0;
};

TEST_F(ControllerTest, ASetupMeasuresWinksInsteadOfCountingThem)
{
    controller_.startSetup();
    for (int i = 0; i < WinkSetup::kWinks - 1; ++i)
        wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{});
    EXPECT_FALSE(controller_.takeFinishedSetup());

    wink(kLeftWink);
    EXPECT_FALSE(controller_.takeFinishedSetup());
    feed(kOpen, 3s);
    const auto setup = controller_.takeFinishedSetup();
    ASSERT_TRUE(setup);
    EXPECT_EQ(setup->winks(), WinkSetup::kWinks);
    EXPECT_EQ(controller_.setup(), nullptr);

    wink(kLeftWink, 2);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(ControllerTest, TwoWinksScrollDown)
{
    wink(kLeftWink);
    wink(kRightWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(ControllerTest, BlinksCountByDefault)
{
    wink(kLeftWink);
    blink();
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollUp});
}

TEST_F(ControllerTest, QuickBlinksAreNotCounted)
{
    wink(kLeftWink);
    blink(99ms);
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(ControllerTest, BriefFaceLossKeepsTheCount)
{
    wink(kLeftWink);
    feed(kNoFace, 300ms);
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(ControllerTest, LongFaceLossDropsTheCount)
{
    wink(kLeftWink);
    wink(kLeftWink);
    EXPECT_EQ(feed(kNoFace, 1500ms), Commands{});
    EXPECT_EQ(keepOpen(), Commands{});
}

// A head turned aside, or someone else's face, can teach the app wider eyes than
// the user's, which then look closed until the user blinks.
TEST_F(ControllerTest, WinksWorkAgainAfterWiderEyes)
{
    feed(PerEye<double>{0.48, 0.48}, 8s);
    feed(kOpen, 3s);
    EXPECT_EQ(controller_.eyes().closedCount(), 2);

    blink(130ms);
    wink(kLeftWink, 2);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(ControllerTest, CancelDropsTheCount)
{
    wink(kLeftWink);
    wink(kLeftWink);
    controller_.cancel();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(ControllerTest, TakesNewSettings)
{
    controller_.configure(Settings{.winks = {.scrollDown = 3, .scrollUp = 2, .countBlinks = false}});
    wink(kLeftWink);
    blink();
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollUp});
}

TEST_F(ControllerTest, NewSettingsKeepTheCalibrationAndThePause)
{
    wink(kLeftWink, 4);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});

    controller_.configure(Settings{.winks = {.togglePause = 6}});
    EXPECT_TRUE(controller_.eyes().calibrated());
    EXPECT_TRUE(controller_.winks().paused());

    wink(kLeftWink, 6);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});
    EXPECT_FALSE(controller_.winks().paused());
}

TEST_F(ControllerTest, ScrollsOnItsOwnWhileTheUserWatches)
{
    controller_.configure(Settings{.autoScrollInterval = 1s, .smoothAutoScroll = false});
    wink(kLeftWink, 5);
    EXPECT_EQ(keepOpen(), Commands{Command::ToggleAutoScroll});
    moved_ = 0;
    feed(kOpen, 3s);
    EXPECT_EQ(moved_, 3 * kUnitsPerStep);

    feed(kNoFace, 3s);
    feed(kBlink, 2s);
    EXPECT_EQ(moved_, 3 * kUnitsPerStep);
    feed(kOpen, 1s);
    EXPECT_EQ(moved_, 4 * kUnitsPerStep);
}

TEST_F(ControllerTest, ScrollsSmoothlyByDefault)
{
    controller_.configure(Settings{.autoScrollInterval = 1s});
    wink(kLeftWink, 5);
    keepOpen();
    moved_ = 0;
    feed(kOpen, 3s);
    EXPECT_NEAR(moved_, 3 * kUnitsPerStep, 2);
}

TEST_F(ControllerTest, ScrollsAWholePageAtATime)
{
    controller_.configure(Settings{.scrollByPage = true, .autoScrollInterval = 1s});
    wink(kLeftWink, 5);
    keepOpen();
    moved_ = 0;
    feed(kOpen, 3s);
    EXPECT_EQ(moved_, 3 * kUnitsPerStep);
}

TEST_F(ControllerTest, WinksChangeThePaceOfScrollingOnItsOwn)
{
    wink(kLeftWink, 5);
    keepOpen();
    wink(kLeftWink, 2);
    EXPECT_EQ(keepOpen(), Commands{Command::Faster});
    EXPECT_EQ(controller_.autoScroll().interval(), 6400ms);
}

TEST_F(ControllerTest, PauseStopsScrollingOnItsOwn)
{
    controller_.configure(Settings{.autoScrollInterval = 1s});
    wink(kLeftWink, 5);
    keepOpen();
    wink(kLeftWink, 4);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});
    moved_ = 0;
    feed(kOpen, 3s);
    EXPECT_EQ(moved_, 0);
}

class WinksOnlyTest : public ControllerTest
{
  protected:
    WinksOnlyTest() { controller_ = Controller(Settings{.winks = {.countBlinks = false}}); }
};

TEST_F(WinksOnlyTest, BlinksDoNotCount)
{
    wink(kLeftWink);
    blink();
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

TEST_F(WinksOnlyTest, BlinksAloneDoNothing)
{
    blink();
    blink();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(WinksOnlyTest, WinksWithEitherEyeCount)
{
    wink(kLeftWink);
    wink(kRightWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollDown});
}

} // namespace
} // namespace libero
