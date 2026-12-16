#include "core/settings_watcher.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

constexpr const char* kBroken = "%YAML:1.0\nscroll_notches: 0\n";

std::filesystem::path writeFile(const std::string& content)
{
    const auto path = std::filesystem::temp_directory_path() /
                      (std::string("libero_watch_") +
                       ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".yml");
    std::ofstream(path) << content;
    return path;
}

// Edits the file as a user would and checks it as the app does.
class SettingsWatcherTest : public ::testing::Test
{
  protected:
    void TearDown() override { std::filesystem::remove(path_); }

    // Every save gets a later write time: file times can be too coarse to tell two
    // quick saves apart.
    void save(const std::string& content)
    {
        version_ += 1s;
        overwrite(content);
    }

    // Changes the content but not the write time, like an editor that still held
    // the file when it was read.
    void overwrite(const std::string& content)
    {
        std::ofstream(path_) << content;
        std::filesystem::last_write_time(path_, version_);
    }

    // Checks the file `after` the previous check.
    std::optional<Settings> poll(Clock::duration after = 500ms)
    {
        now_ += after;
        return watcher_.poll(now_);
    }

    // The file exists before the watcher starts, as settings.yml does.
    const std::filesystem::path path_ = writeFile("%YAML:1.0\ncamera: 1\n");
    std::filesystem::file_time_type version_ = std::filesystem::last_write_time(path_);
    SettingsWatcher watcher_{path_};
    Clock::time_point now_ = Clock::time_point{} + 1h;
};

TEST_F(SettingsWatcherTest, TheFileAtTheStartCountsAsRead)
{
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(poll(), std::nullopt);
}

TEST_F(SettingsWatcherTest, ReadsAnEditOnceWhenTheFileHasSettled)
{
    save("%YAML:1.0\ncamera: 2\n");
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(poll(), Settings{.camera = 2});
    EXPECT_EQ(poll(), std::nullopt);
}

TEST_F(SettingsWatcherTest, WaitsWhileTheFileKeepsChanging)
{
    save("%YAML:1.0\ncamera: 2\n");
    poll();
    save("%YAML:1.0\ncamera: 3\n");
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(poll(), Settings{.camera = 3});
}

TEST_F(SettingsWatcherTest, ChecksTwiceASecond)
{
    save("%YAML:1.0\ncamera: 2\n");
    poll();
    EXPECT_EQ(poll(499ms), std::nullopt);
    EXPECT_EQ(poll(1ms), Settings{.camera = 2});
}

TEST_F(SettingsWatcherTest, ExplainsAnEditWithAnError)
{
    save(kBroken);
    poll();
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(watcher_.error(), "settings.yml: scroll_notches must be 1 to 50");
}

TEST_F(SettingsWatcherTest, ForgetsTheErrorOnceTheFileIsFixed)
{
    save(kBroken);
    poll();
    poll();
    save("%YAML:1.0\ncamera: 2\n");
    poll();
    EXPECT_EQ(poll(), Settings{.camera = 2});
    EXPECT_EQ(watcher_.error(), "");
}

TEST_F(SettingsWatcherTest, KeepsTryingAnEditItCouldNotRead)
{
    save(kBroken);
    poll();
    poll();
    overwrite("%YAML:1.0\ncamera: 2\n");
    EXPECT_EQ(poll(), Settings{.camera = 2});
}

// Editors may save under another name and rename the file afterwards, so it can
// be gone for a moment. Its defaults would replace every setting in use.
TEST_F(SettingsWatcherTest, IgnoresAMissingFile)
{
    std::filesystem::remove(path_);
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(poll(), std::nullopt);
    EXPECT_EQ(watcher_.error(), "");
}

} // namespace
} // namespace libero
