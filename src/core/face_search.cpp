#include "core/face_search.hpp"

#include <opencv2/core.hpp>

#include <chrono>
#include <cstdlib>

namespace libero
{
namespace
{

// The margin is wide enough for the face to move between two frames, and narrow
// to keep the detector's work small, which grows with the area searched.
constexpr double kSearchMargin = 0.3; // share of the face size, on each side
constexpr double kSizeChange = 1.3;   // largest growth or shrinkage looked for

// The search area follows the face only once it has moved or resized by this
// share of its size. A face that keeps still is then searched the same way in
// every frame and found at the same spot, so its landmarks do not jitter. The
// face never comes closer to the area's edge than the margin less this share,
// where the detector would place it less well.
constexpr double kFollowAfter = 0.1;

// Searching the whole image costs several times more than following a face, so
// while nobody is in view it is done only a few times a second.
constexpr auto kAwayAfter = std::chrono::seconds(1);
constexpr auto kAwaySearchInterval = std::chrono::milliseconds(200);

bool movedAway(const cv::Rect& face, const cv::Rect& anchor)
{
    const double limit = anchor.width * kFollowAfter;
    return std::abs(face.x - anchor.x) > limit || std::abs(face.y - anchor.y) > limit ||
           std::abs(face.width - anchor.width) > limit;
}

} // namespace

std::optional<FaceSearch::Area> FaceSearch::nearLastFace(cv::Size size) const
{
    if (!anchor_)
        return std::nullopt;

    const int margin = cvRound(anchor_->width * kSearchMargin);
    const cv::Rect window(anchor_->x - margin, anchor_->y - margin, anchor_->width + 2 * margin,
                          anchor_->height + 2 * margin);
    if ((window & cv::Rect({}, size)).empty())
        return std::nullopt;
    return Area{window, cvRound(anchor_->width / kSizeChange), cvRound(anchor_->width * kSizeChange)};
}

bool FaceSearch::wholeImageDue(Clock::time_point now) const
{
    const bool away = now - lastSeen_ > kAwayAfter;
    return !away || now - lastWholeSearch_ >= kAwaySearchInterval;
}

void FaceSearch::found(const cv::Rect& face, Clock::time_point now)
{
    lastSeen_ = now;
    if (!anchor_ || movedAway(face, *anchor_))
        anchor_ = face;
}

} // namespace libero
