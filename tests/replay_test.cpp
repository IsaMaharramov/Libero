#include "core/controller.hpp"
#include "core/eye_recording.hpp"

#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <vector>

namespace libero
{
namespace
{

using Commands = std::vector<Command>;

// A recording in tests/recordings and the commands it should make. A recording
// that shows a problem, made with R in the preview, goes there with the commands
// that should have run.
struct Replay
{
    std::string file;
    Commands commands;
};

const std::vector<Replay> kReplays{
    {"winks.csv", {Command::ScrollDown, Command::ScrollUp}},
    {"blinks.csv", {Command::ScrollDown}},
    {"face-lost.csv", {Command::TogglePause, Command::TogglePause}},
    {"low-frame-rate.csv", {Command::ToggleAutoScroll, Command::Faster, Command::ToggleAutoScroll}},
};

void PrintTo(const Replay& replay, std::ostream* out)
{
    *out << replay.file;
}

// Feeds each frame to the Controller as the camera did, with the settings the
// recording was made with.
Commands replay(const EyeRecording& recording)
{
    Controller controller(recording.settings);
    Commands commands;
    for (const auto& [time, ratios] : recording.frames)
    {
        if (const Command command = controller.update(ratios, Clock::time_point(time));
            command != Command::None)
            commands.push_back(command);
    }
    return commands;
}

class ReplayTest : public ::testing::TestWithParam<Replay>
{
};

TEST_P(ReplayTest, MakesTheCommandsOfItsWinks)
{
    const EyeRecording recording = readRecording(LIBERO_RECORDINGS_DIR "/" + GetParam().file);
    EXPECT_EQ(replay(recording), GetParam().commands);
}

INSTANTIATE_TEST_SUITE_P(Recordings, ReplayTest, ::testing::ValuesIn(kReplays), [](const auto& info) {
    std::string name = info.param.file.substr(0, info.param.file.find('.'));
    std::erase(name, '-');
    return name;
});

} // namespace
} // namespace libero
