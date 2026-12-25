#pragma once

#include "core/clock.hpp"
#include "core/landmarks.hpp"
#include "core/settings.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <utility>
#include <vector>

namespace libero
{

// The eye aspect ratio of each eye in one camera frame, or nothing when the
// frame showed no face: what the Controller takes.
using EyeRatios = std::optional<PerEye<double>>;

// The eyes of each camera frame and the settings they were counted with, which
// replay through the Controller as the camera fed it. A problem someone records
// can so become a test.
struct EyeRecording
{
    Settings settings;
    std::vector<std::pair<Clock::duration, EyeRatios>> frames; // time since the start
};

// Reads what EyeRecorder wrote. Throws std::runtime_error, naming the line, if
// the file is broken.
EyeRecording readRecording(const std::filesystem::path& file);

// Writes a recording as CSV: the settings in comment lines at the top, then a
// line for each frame with the milliseconds since the start and the ratios of
// the eye on the left of the image and the one on the right, both empty without
// a face. The settings are those at the start.
class EyeRecorder
{
  public:
    // Replaces the file. Throws std::runtime_error if it cannot be written.
    EyeRecorder(const std::filesystem::path& file, const Settings& settings);

    void add(const EyeRatios& ratios, Clock::time_point now);

    // Closes the file. Throws std::runtime_error if not all of the recording is in
    // it, for example because the disk is full.
    void finish();

  private:
    void throwIfFailed() const;

    std::filesystem::path file_;
    std::ofstream out_;
    std::optional<Clock::time_point> start_;
};

} // namespace libero
