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

    // Feeds the same ratios for `duration` and collects the commands produced.
    Commands feed(const Ears& ears, Clock::duration duration)
    {
        Commands commands;
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
        {
            if (const Command command = controller_.update(ears, now_); command != Command::None)
                commands.push_back(command);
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

    // Natural blinks are shorter than deliberate winks.
    void blink()
    {
        feed(kBlink, 100ms);
        feed(kOpen, 100ms);
    }

    Commands keepOpen() { return feed(kOpen, 1s); }

    Controller controller_{Settings{}};
    Clock::time_point now_{};
};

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

TEST_F(ControllerTest, CancelDropsTheCount)
{
    wink(kLeftWink);
    wink(kLeftWink);
    controller_.cancel();
    EXPECT_EQ(keepOpen(), Commands{});
}

TEST_F(ControllerTest, TakesNewSettings)
{
    controller_.configure(Settings{.countBlinks = false, .winks = {.scrollDown = 3, .scrollUp = 2}});
    wink(kLeftWink);
    blink();
    wink(kLeftWink);
    EXPECT_EQ(keepOpen(), Commands{Command::ScrollUp});
}

TEST_F(ControllerTest, NewSettingsKeepTheCalibrationAndThePause)
{
    wink(kLeftWink, 4);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});

    controller_.configure(Settings{.winks = {.togglePause = 5}});
    EXPECT_TRUE(controller_.eyes().calibrated());
    EXPECT_TRUE(controller_.winks().paused());

    wink(kLeftWink, 5);
    EXPECT_EQ(keepOpen(), Commands{Command::TogglePause});
    EXPECT_FALSE(controller_.winks().paused());
}

class WinksOnlyTest : public ControllerTest
{
  protected:
    WinksOnlyTest() { controller_ = Controller(Settings{.countBlinks = false}); }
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
