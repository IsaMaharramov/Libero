#include "core/frame_rate.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class FrameRateTest : public ::testing::Test
{
  protected:
    // Ticks the meter every `interval` for `duration`.
    void run(Clock::duration interval, Clock::duration duration)
    {
        for (const auto end = now_ + duration; now_ < end; now_ += interval)
            meter_.tick(now_);
    }

    FrameRate meter_;
    Clock::time_point now_{};
};

TEST_F(FrameRateTest, ReadsZeroUntilTheSecondFrame)
{
    EXPECT_EQ(meter_.fps(), 0.0);
    meter_.tick(now_);
    EXPECT_EQ(meter_.fps(), 0.0);
}

TEST_F(FrameRateTest, ReadsASteadyRateExactly)
{
    run(25ms, 100ms);
    EXPECT_NEAR(meter_.fps(), 40.0, 1e-9);
}

TEST_F(FrameRateTest, FollowsANewRateWithinSeconds)
{
    run(25ms, 3s);
    run(100ms, 3s);
    EXPECT_NEAR(meter_.fps(), 10.0, 0.1);
}

TEST_F(FrameRateTest, AFrozenCameraPullsTheRateDown)
{
    run(25ms, 2s);
    now_ += 1s;
    meter_.tick(now_);
    EXPECT_LT(meter_.fps(), 5.0);
}

} // namespace
} // namespace libero
