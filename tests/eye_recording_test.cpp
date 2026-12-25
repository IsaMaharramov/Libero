#include "core/eye_recording.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class EyeRecordingTest : public ::testing::Test
{
  protected:
    void TearDown() override { std::filesystem::remove(file_); }

    void write(const std::string& text) { std::ofstream(file_) << text; }

    const std::filesystem::path file_ =
        std::filesystem::temp_directory_path() /
        (std::string("libero_recording_") + ::testing::UnitTest::GetInstance()->current_test_info()->name() +
         ".csv");
};

TEST_F(EyeRecordingTest, ReadsBackWhatItRecorded)
{
    Settings settings;
    settings.winks.scrollDown = 3;
    settings.winks.scrollUp = 2;
    settings.language = "fr";
    const Clock::time_point start = Clock::now();
    EyeRecorder recorder(file_, settings);
    recorder.add(PerEye<double>{0.2912, 0.28}, start);
    recorder.add(std::nullopt, start + 33ms);
    recorder.add(PerEye<double>{0.05, 0.27}, start + 66ms);
    recorder.finish();

    const EyeRecording recording = readRecording(file_);
    EXPECT_EQ(recording.settings, settings);
    ASSERT_EQ(recording.frames.size(), 3u);
    EXPECT_EQ(recording.frames[0].first, 0ms);
    EXPECT_EQ(recording.frames[0].second, (PerEye<double>{0.2912, 0.28}));
    EXPECT_EQ(recording.frames[1].first, 33ms);
    EXPECT_FALSE(recording.frames[1].second);
    EXPECT_EQ(recording.frames[2].first, 66ms);
    EXPECT_EQ(recording.frames[2].second, (PerEye<double>{0.05, 0.27}));
}

// Every write to this Linux device fails as on a full disk.
TEST(EyeRecorderTest, TellsThatTheDiskIsFull)
{
    const std::filesystem::path fullDisk = "/dev/full";
    if (!std::filesystem::exists(fullDisk))
        GTEST_SKIP() << "there is no " << fullDisk;
    EyeRecorder recorder(fullDisk, Settings{});
    recorder.add(PerEye<double>{0.29, 0.28}, Clock::now());
    EXPECT_THROW(recorder.finish(), std::runtime_error);
}

TEST_F(EyeRecordingTest, ReadsLinesEndedForWindows)
{
    write("time_ms,left,right\r\n0,0.3,0.3\r\n33,,\r\n");
    EXPECT_EQ(readRecording(file_).frames.size(), 2u);
}

TEST_F(EyeRecordingTest, NamesABrokenLine)
{
    write("# a comment\ntime_ms,left,right\n0,0.3,0.3\n33,0.3\n");
    try
    {
        readRecording(file_);
        FAIL() << "a broken line was read";
    }
    catch (const std::runtime_error& error)
    {
        EXPECT_TRUE(std::string(error.what()).ends_with("line 4: not a frame"));
    }
}

} // namespace
} // namespace libero
