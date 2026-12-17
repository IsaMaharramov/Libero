#include "app/preview_text.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

constexpr double kDimRoom = 20;
constexpr double kLitRoom = 120;

class PreviewTextTest : public ::testing::Test
{
  protected:
    PreviewText shown(double brightness = kLitRoom) const
    {
        const PreviewState state{.landmarks = face_,
                                 .eyes = eyes_,
                                 .winks = winks_,
                                 .lastCommand = lastCommand_,
                                 .fps = 30.0,
                                 .notice = notice_,
                                 .autoScrollInterval = autoScrollInterval_,
                                 .scrollByPage = scrollByPage_,
                                 .setup = setup_ ? &*setup_ : nullptr};
        return describe(state, brightness);
    }

    void calibrate()
    {
        for (const auto end = now_ + 2s; now_ < end; now_ += 33ms)
            eyes_.update({0.3, 0.3}, now_);
    }

    // Feeds one eye state to the wink counter at 30 fps.
    void feed(bool eyesClosed, Clock::duration duration)
    {
        for (const auto end = now_ + duration; now_ < end; now_ += 33ms)
            winks_.update(eyesClosed, now_);
    }

    void wink(int times)
    {
        for (int i = 0; i < times; ++i)
        {
            feed(true, 250ms);
            feed(false, 250ms);
        }
    }

    std::optional<Landmarks> face_ = Landmarks(kLandmarkCount);
    EyePair eyes_;
    WinkCounter winks_;
    Command lastCommand_ = Command::None;
    std::string notice_;
    std::chrono::milliseconds autoScrollInterval_ = 8s;
    bool scrollByPage_ = false;
    std::optional<WinkSetup> setup_;
    // A real clock reads long after its epoch.
    Clock::time_point now_ = Clock::time_point{} + 1h;
};

TEST_F(PreviewTextTest, GuidesThroughTheSetup)
{
    setup_.emplace();
    EXPECT_EQ(shown().status, "Setup: keep your eyes open");
    EXPECT_EQ(shown().help, "Then wink 3 times as you would to scroll");

    calibrate();
    EXPECT_EQ(shown().status, "Setup: wink 3 times");
    EXPECT_EQ(shown().help, "Wink as you would to scroll");

    setup_->update(1.0, now_);
    setup_->update(0.2, now_ + 100ms);
    setup_->update(1.0, now_ + 300ms);
    EXPECT_EQ(shown().status, "Setup: 1 of 3 winks");
}

TEST_F(PreviewTextTest, AsksForAFaceBeforeTheSetup)
{
    setup_.emplace();
    face_.reset();
    EXPECT_EQ(shown().status, "No face in view");
}

TEST_F(PreviewTextTest, AsksForLightWhenNoFaceIsFoundInADarkImage)
{
    face_.reset();
    EXPECT_EQ(shown(kDimRoom).status, "Too dark to see your face");
    EXPECT_EQ(shown(kDimRoom).help, "Turn on a light in front of you");
}

TEST_F(PreviewTextTest, AsksToFaceTheCameraWhenNoFaceIsFoundInALitImage)
{
    face_.reset();
    EXPECT_EQ(shown().status, "No face in view");
    EXPECT_EQ(shown().help, "Sit facing the camera");
}

TEST_F(PreviewTextTest, CalibratesBeforeAnythingElse)
{
    EXPECT_EQ(shown().status, "Calibrating: keep your eyes open");
}

TEST_F(PreviewTextTest, ListsTheCommandsOnceReady)
{
    calibrate();
    EXPECT_EQ(shown().status, "Ready");
    EXPECT_EQ(shown().help, "2 down, 3 up, 4 pause, 5 auto-scroll");
}

TEST_F(PreviewTextTest, NamesTheCommandTheWinksSoFarWillRun)
{
    calibrate();
    wink(2);
    EXPECT_EQ(shown().status, "2 winks: scroll down");
}

TEST_F(PreviewTextTest, NamesTheCommandThatJustRan)
{
    calibrate();
    lastCommand_ = Command::ScrollUp;
    EXPECT_EQ(shown().status, "Scrolled up");
}

TEST_F(PreviewTextTest, TellsHowToResumeWhilePaused)
{
    calibrate();
    wink(4);
    feed(false, 1s);
    EXPECT_EQ(shown().status, "Paused");
    EXPECT_EQ(shown().help, "Wink 4 times to resume");
}

TEST_F(PreviewTextTest, NamesThePaceWhileScrollingOnItsOwn)
{
    calibrate();
    wink(5);
    feed(false, 1s);
    EXPECT_EQ(shown().status, "Scrolling: 8.0 s per notch");
    EXPECT_EQ(shown().help, "2 faster, 3 slower, 4 pause, 5 stop");

    wink(2);
    EXPECT_EQ(shown().status, "2 winks: faster");
}

TEST_F(PreviewTextTest, NamesAPageAsTheStepOfPageScrolling)
{
    calibrate();
    wink(5);
    feed(false, 1s);
    scrollByPage_ = true;
    autoScrollInterval_ = 60s;
    EXPECT_EQ(shown().status, "Scrolling: 60 s per page");
}

TEST_F(PreviewTextTest, NamesTheNewPace)
{
    calibrate();
    wink(5);
    feed(false, 1s);
    lastCommand_ = Command::Faster;
    autoScrollInterval_ = 6400ms;
    EXPECT_EQ(shown().status, "Faster: 6.4 s per notch");

    lastCommand_ = Command::Slower;
    autoScrollInterval_ = 12400ms;
    EXPECT_EQ(shown().status, "Slower: 12 s per notch");
}

TEST_F(PreviewTextTest, SaysWhenScrollingOnItsOwnStops)
{
    calibrate();
    wink(5);
    feed(false, 1s);
    wink(5);
    feed(false, 1s);
    lastCommand_ = Command::ToggleAutoScroll;
    EXPECT_EQ(shown().status, "Stopped scrolling");
}

TEST_F(PreviewTextTest, ShowsANoticeInPlaceOfTheHelp)
{
    notice_ = "settings.yml: scroll_notches must be 1 to 50";
    EXPECT_EQ(shown().status, "Calibrating: keep your eyes open");
    EXPECT_EQ(shown().help, notice_);
}

TEST_F(PreviewTextTest, NamesTheCameraItWaitsFor)
{
    EXPECT_EQ(describeCameraWait(1, "").status, "Waiting for camera 1");
    EXPECT_EQ(describeCameraWait(1, "").help, "Close other apps that use the camera");
    EXPECT_EQ(describeCameraWait(1, "Settings updated").help, "Settings updated");
}

// A problem found at startup shows while the face models still load.
TEST_F(PreviewTextTest, LoadingShowsANotice)
{
    EXPECT_EQ(describeLoading("").status, "Starting");
    EXPECT_EQ(describeLoading("").help, "Loading the face models");
    EXPECT_EQ(describeLoading("Cannot write the file").help, "Cannot write the file");
}

} // namespace
} // namespace libero
