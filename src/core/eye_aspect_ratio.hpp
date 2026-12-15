#pragma once

#include "core/landmarks.hpp"

namespace libero
{

// Eye aspect ratio of each eye (Soukupova and Cech, CVWW 2016): the height of the
// eye opening relative to its width. Drops towards 0 as the eye closes.
PerEye<double> eyeAspectRatios(const Landmarks& landmarks);

} // namespace libero
