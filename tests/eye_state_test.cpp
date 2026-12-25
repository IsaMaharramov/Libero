#include "core/eye_state.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

// Feeds eye aspect ratios as a 30 fps camera would.
class EyeStateTest : public ::testing::Test
{
  protected:
    bool update(double ear)
    {
        now_ += 33ms;
        return eye_.update(ear, now_);
    }

    void feed(double ear, Clock::duration duration)
    {
        for (const auto end = now_ + duration; now_ < end;)
            update(ear);
    }

    void calibrate(double ear)
    {
        while (!eye_.calibrated())
            update(ear);
    }

    EyeState eye_;
    Clock::time_point now_{};
};

TEST_F(EyeStateTest, ReportsOpenWhileCalibrating)
{
    for (int i = 0; i < 10; ++i)
        EXPECT_FALSE(update(0.05));
    EXPECT_FALSE(eye_.calibrated());
}

TEST_F(EyeStateTest, LearnsTheOpenEyeBaseline)
{
    calibrate(0.30);
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.30);
}

TEST_F(EyeStateTest, ClosesRelativeToBaseline)
{
    calibrate(0.30);
    EXPECT_FALSE(update(0.21));
    EXPECT_TRUE(update(0.15));
}

TEST_F(EyeStateTest, StaysClosedUntilClearlyOpen)
{
    calibrate(0.30);
    update(0.10);
    EXPECT_TRUE(update(0.22));
    EXPECT_FALSE(update(0.27));
}

TEST_F(EyeStateTest, AdaptsToNarrowerEyes)
{
    calibrate(0.30);
    feed(0.22, 6s);
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.22);
    EXPECT_TRUE(update(0.13));
}

TEST_F(EyeStateTest, ClosedFramesDoNotLowerBaseline)
{
    calibrate(0.30);
    feed(0.05, 20s);
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.30);
}

TEST_F(EyeStateTest, ABlinkTellsAnEyeThatLooksNarrowerFromAShutOne)
{
    calibrate(0.30);
    feed(0.18, 4s);
    EXPECT_TRUE(eye_.closed());

    feed(0.05, 130ms);
    EXPECT_FALSE(update(0.18));
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.18);
    EXPECT_TRUE(update(0.10));
}

TEST_F(EyeStateTest, JitterOfAShutEyeIsNoBlink)
{
    calibrate(0.30);
    for (int i = 0; i < 300; ++i)
    {
        update(0.10);
        update(0.13);
        update(0.04);
    }
    EXPECT_TRUE(eye_.closed());
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.30);
}

TEST_F(EyeStateTest, AShutEyeStaysClosedWhenSqueezed)
{
    calibrate(0.30);
    feed(0.12, 4s);
    feed(0.05, 200ms);
    EXPECT_TRUE(update(0.12));
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.30);
}

TEST_F(EyeStateTest, FallingAsleepIsNoBlink)
{
    calibrate(0.30);
    feed(0.18, 6s);
    feed(0.05, 2s);
    EXPECT_TRUE(update(0.18));
    EXPECT_DOUBLE_EQ(eye_.baseline(), 0.30);
}

TEST_F(EyeStateTest, MeasuresOpennessAgainstTheBaseline)
{
    update(0.30);
    EXPECT_EQ(eye_.openness(), 0.0);

    calibrate(0.30);
    update(0.15);
    EXPECT_DOUBLE_EQ(eye_.openness(), 0.5);
}

TEST_F(EyeStateTest, CalibratesAgainAfterALongAbsence)
{
    for (const double back : {0.25, 0.15})
    {
        calibrate(0.30);
        now_ += 30s;
        EXPECT_FALSE(update(back));
        EXPECT_FALSE(eye_.calibrated());

        calibrate(back);
        EXPECT_DOUBLE_EQ(eye_.baseline(), back);
        now_ += 30s;
        update(0.30);
    }
}

TEST(EyeStateWindowTest, CoversTenSecondsAtAnyFrameRate)
{
    for (const auto frameTime : {16ms, 33ms, 66ms})
    {
        EyeState eye;
        Clock::time_point now{};
        const auto feed = [&](double ear, Clock::duration duration) {
            for (const auto end = now + duration; now < end; now += frameTime)
                eye.update(ear, now);
        };

        feed(0.30, 5s);
        feed(0.22, 4s);
        EXPECT_DOUBLE_EQ(eye.baseline(), 0.30) << frameTime.count() << " ms frames";
        feed(0.22, 2s);
        EXPECT_DOUBLE_EQ(eye.baseline(), 0.22) << frameTime.count() << " ms frames";
    }
}

// The two eyes rarely measure the same, so each one calibrates to its own value.
class EyePairTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        while (!eyes_.calibrated())
            update({0.30, 0.24});
    }

    // Returns how many eyes are closed after this frame.
    int update(const PerEye<double>& ears)
    {
        now_ += 33ms;
        eyes_.update(ears, now_);
        return eyes_.closedCount();
    }

    EyePair eyes_;
    Clock::time_point now_{};
};

TEST_F(EyePairTest, WinkClosesOneEye)
{
    EXPECT_EQ(update({0.05, 0.24}), 1);
    EXPECT_TRUE(eyes_.closed(0));
    EXPECT_FALSE(eyes_.closed(1));

    EXPECT_EQ(update({0.30, 0.24}), 0);
    EXPECT_EQ(update({0.30, 0.05}), 1);
    EXPECT_TRUE(eyes_.closed(1));
}

TEST_F(EyePairTest, BlinkClosesBothEyes)
{
    EXPECT_EQ(update({0.05, 0.05}), 2);
}

TEST_F(EyePairTest, ComparesEachEyeWithItsOwnBaseline)
{
    EXPECT_EQ(update({0.30, 0.18}), 0);
    EXPECT_EQ(update({0.30, 0.14}), 1);
}

TEST_F(EyePairTest, MeasuresEachEyeAgainstItsOwnBaseline)
{
    update({0.15, 0.18});
    EXPECT_NEAR(eyes_.openness(0), 0.50, 1e-9);
    EXPECT_NEAR(eyes_.openness(1), 0.75, 1e-9);
}

TEST_F(EyePairTest, NewThresholdsKeepTheBaselines)
{
    const EyeThresholds lower{.closeRatio = 0.5, .openRatio = 0.6};
    eyes_.setThresholds(lower);
    EXPECT_EQ(eyes_.thresholds(), lower);
    EXPECT_TRUE(eyes_.calibrated());

    EXPECT_EQ(update({0.18, 0.24}), 0);
    EXPECT_EQ(update({0.14, 0.24}), 1);
}

} // namespace
} // namespace libero
