#include "core/eye_state.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

EyeState calibratedAt(double ear)
{
    EyeState eyes;
    while (!eyes.calibrated())
        eyes.update(ear);
    return eyes;
}

TEST(EyeStateTest, ReportsOpenWhileCalibrating)
{
    EyeState eyes;
    for (int i = 0; i < 10; ++i)
        EXPECT_FALSE(eyes.update(0.05));
    EXPECT_FALSE(eyes.calibrated());
}

TEST(EyeStateTest, LearnsTheOpenEyeBaseline)
{
    EXPECT_DOUBLE_EQ(calibratedAt(0.30).baseline(), 0.30);
}

TEST(EyeStateTest, ClosesRelativeToBaseline)
{
    EyeState eyes = calibratedAt(0.30);
    EXPECT_FALSE(eyes.update(0.21));
    EXPECT_TRUE(eyes.update(0.15));
}

TEST(EyeStateTest, StaysClosedUntilClearlyOpen)
{
    EyeState eyes = calibratedAt(0.30);
    eyes.update(0.10);
    EXPECT_TRUE(eyes.update(0.22));
    EXPECT_FALSE(eyes.update(0.27));
}

TEST(EyeStateTest, AdaptsToNarrowerEyes)
{
    EyeState eyes = calibratedAt(0.30);
    for (int i = 0; i < 400; ++i)
        eyes.update(0.22);
    EXPECT_DOUBLE_EQ(eyes.baseline(), 0.22);
    EXPECT_TRUE(eyes.update(0.13));
}

TEST(EyeStateTest, ClosedFramesDoNotLowerBaseline)
{
    EyeState eyes = calibratedAt(0.30);
    for (int i = 0; i < 400; ++i)
        eyes.update(0.05);
    EXPECT_DOUBLE_EQ(eyes.baseline(), 0.30);
}

} // namespace
} // namespace libero
