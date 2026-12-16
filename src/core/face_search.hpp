#pragma once

#include "core/clock.hpp"

#include <opencv2/core/types.hpp>

#include <optional>

namespace libero
{

// Decides where to look for the face in each frame. A face moves and changes size
// little between frames, so it is looked for first around its last position at
// about its last size, which skips most of a detector's work. The whole image is
// searched only when that fails, and only a few times a second while nobody is in
// view.
class FaceSearch
{
  public:
    // A part of the image and the range of face sizes to look for in it. The
    // window keeps a margin around the face, so it may reach past the image's edge.
    struct Area
    {
        cv::Rect window;
        int minSide;
        int maxSide;
    };

    // Where to look first in an image of `size`. Empty before any face was found,
    // or when the last face lies outside the image.
    std::optional<Area> nearLastFace(cv::Size size) const;

    // Whether to search the whole image now, after nothing was found near.
    bool wholeImageDue(Clock::time_point now) const;
    void searchedWholeImage(Clock::time_point now) { lastWholeSearch_ = now; }

    void found(const cv::Rect& face, Clock::time_point now);

  private:
    // The face the search area was last built around.
    std::optional<cv::Rect> anchor_;
    Clock::time_point lastSeen_{};
    Clock::time_point lastWholeSearch_{};
};

} // namespace libero
