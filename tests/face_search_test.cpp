#include "core/face_search.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

const cv::Size kImage{320, 240};
const cv::Rect kFace{100, 60, 80, 80};

class FaceSearchTest : public ::testing::Test
{
  protected:
    // Where the search looks first. Throws, which fails the test, if it would
    // search the whole image instead.
    FaceSearch::Area nearArea() const { return search_.nearLastFace(kImage).value(); }

    FaceSearch search_;
    // A real clock reads long after its epoch.
    Clock::time_point now_ = Clock::time_point{} + 1h;
};

TEST_F(FaceSearchTest, SearchesTheWholeImageFirst)
{
    EXPECT_FALSE(search_.nearLastFace(kImage));
    EXPECT_TRUE(search_.wholeImageDue(now_));
}

TEST_F(FaceSearchTest, LooksAroundTheLastFaceAtAboutItsSize)
{
    search_.found(kFace, now_);

    const FaceSearch::Area area = nearArea();
    EXPECT_EQ(area.window, cv::Rect(76, 36, 128, 128));
    EXPECT_EQ(area.minSide, 62);
    EXPECT_EQ(area.maxSide, 104);
}

TEST_F(FaceSearchTest, KeepsTheMarginAtTheImageEdge)
{
    search_.found({0, 0, 80, 80}, now_);
    EXPECT_EQ(nearArea().window, cv::Rect(-24, -24, 128, 128));
}

TEST_F(FaceSearchTest, KeepsTheAreaWhileTheFaceMovesALittle)
{
    search_.found(kFace, now_);
    search_.found(kFace + cv::Point(6, -6), now_);
    EXPECT_EQ(nearArea().window, cv::Rect(76, 36, 128, 128));
}

TEST_F(FaceSearchTest, FollowsAFaceThatMovesAway)
{
    search_.found(kFace, now_);
    search_.found(kFace + cv::Point(10, 0), now_);
    EXPECT_EQ(nearArea().window, cv::Rect(86, 36, 128, 128));
}

TEST_F(FaceSearchTest, FollowsAFaceThatGrows)
{
    search_.found(kFace, now_);
    search_.found({100, 60, 100, 100}, now_);
    EXPECT_EQ(nearArea().maxSide, 130);
}

TEST_F(FaceSearchTest, GivesNoAreaForAFaceOutsideTheImage)
{
    search_.found({400, 60, 80, 80}, now_);
    EXPECT_FALSE(search_.nearLastFace(kImage));
}

TEST_F(FaceSearchTest, SearchesTheWholeImageInEveryFrameJustAfterALoss)
{
    search_.found(kFace, now_);
    search_.searchedWholeImage(now_ + 33ms);
    EXPECT_TRUE(search_.wholeImageDue(now_ + 66ms));
}

TEST_F(FaceSearchTest, SearchesTheWholeImageFiveTimesASecondWhileNobodyIsThere)
{
    search_.found(kFace, now_);
    const auto later = now_ + 2s;
    search_.searchedWholeImage(later);
    EXPECT_FALSE(search_.wholeImageDue(later + 100ms));
    EXPECT_TRUE(search_.wholeImageDue(later + 200ms));
}

} // namespace
} // namespace libero
