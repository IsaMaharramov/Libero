#pragma once

#include "core/landmarks.hpp"

namespace libero
{

// Mean eye aspect ratio of both eyes (Soukupova and Cech, CVWW 2016): the height
// of the eye opening relative to its width. Drops towards 0 as the eyes close.
double eyeAspectRatio(const Landmarks& landmarks);

} // namespace libero
