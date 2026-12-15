#include "core/settings.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class SettingsTest : public ::testing::Test
{
  protected:
    void TearDown() override { std::filesystem::remove(path_); }

    std::filesystem::path write(const std::string& content)
    {
        std::ofstream(path_) << content;
        return path_;
    }

    const std::filesystem::path path_ =
        std::filesystem::temp_directory_path() /
        (std::string("libero_") + ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".yml");
};

TEST_F(SettingsTest, MissingFileKeepsDefaults)
{
    EXPECT_EQ(loadSettings(path_), Settings{});
}

TEST_F(SettingsTest, ReadsValues)
{
    const Settings settings =
        loadSettings(write("%YAML:1.0\ncamera: 2\nalways_on_top: false\nscroll_notches: 5\n"
                           "scroll_down_winks: 3\nscroll_up_winks: 2\nwink_gap_ms: 900\n"));

    EXPECT_EQ(settings.camera, 2);
    EXPECT_FALSE(settings.alwaysOnTop);
    EXPECT_EQ(settings.scrollNotches, 5);
    EXPECT_EQ(settings.winks.scrollDown, 3);
    EXPECT_EQ(settings.winks.scrollUp, 2);
    EXPECT_EQ(settings.winks.gap, 900ms);
}

TEST_F(SettingsTest, RejectsASingleWinkCommand)
{
    EXPECT_THROW(loadSettings(write("%YAML:1.0\nscroll_down_winks: 1\n")), std::invalid_argument);
}

TEST_F(SettingsTest, RejectsTwoCommandsWithOneCount)
{
    EXPECT_THROW(loadSettings(write("%YAML:1.0\nscroll_up_winks: 2\n")), std::invalid_argument);
}

TEST_F(SettingsTest, RejectsATooShortGap)
{
    EXPECT_THROW(loadSettings(write("%YAML:1.0\nwink_gap_ms: 100\n")), std::invalid_argument);
}

TEST_F(SettingsTest, ExplainsAMissingHeader)
{
    EXPECT_THROW(loadSettings(write("camera: 1\n")), std::runtime_error);
}

TEST(ShippedSettingsTest, MatchCodeDefaults)
{
    EXPECT_EQ(loadSettings(LIBERO_SETTINGS_FILE), Settings{});
}

} // namespace
} // namespace libero
