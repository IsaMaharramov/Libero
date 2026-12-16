#include "core/settings.hpp"

#include <gtest/gtest.h>

#include <exception>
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

    // The message loadSettings rejects `content` with, or nothing if it accepts it.
    std::string errorFor(const std::string& content)
    {
        try
        {
            loadSettings(write(content));
        }
        catch (const std::exception& error)
        {
            return error.what();
        }
        return {};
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
    const Settings settings = loadSettings(
        write("%YAML:1.0\ncamera: 2\nalways_on_top: false\nscroll_notches: 5\nscroll_by_page: true\n"
              "count_blinks: false\nscroll_down_winks: 3\nscroll_up_winks: 2\nwink_gap_ms: 900\n"
              "eye_close_ratio: 0.5\nshow_eye_openness: true\n"));

    EXPECT_EQ(settings.camera, 2);
    EXPECT_FALSE(settings.alwaysOnTop);
    EXPECT_EQ(settings.scrollNotches, 5);
    EXPECT_TRUE(settings.scrollByPage);
    EXPECT_FALSE(settings.countBlinks);
    EXPECT_EQ(settings.winks.scrollDown, 3);
    EXPECT_EQ(settings.winks.scrollUp, 2);
    EXPECT_EQ(settings.winks.gap, 900ms);
    EXPECT_DOUBLE_EQ(settings.eyes.closeRatio, 0.5);
    EXPECT_TRUE(settings.showEyeOpenness);
}

TEST_F(SettingsTest, NamesAnUnknownKey)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_notch: 5\n"), "settings.yml: unknown setting \"scroll_notch\"");
}

TEST_F(SettingsTest, NamesAValueOfTheWrongType)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_notches: 2.5\n"),
              "settings.yml: scroll_notches must be a whole number");
    EXPECT_EQ(errorFor("%YAML:1.0\neye_close_ratio: low\n"),
              "settings.yml: eye_close_ratio must be a number");
    EXPECT_EQ(errorFor("%YAML:1.0\nalways_on_top: yes\n"),
              "settings.yml: always_on_top must be true or false");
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
    EXPECT_EQ(errorFor("camera: 1\n"), "settings.yml: the first line must be %YAML:1.0");
    EXPECT_EQ(errorFor(""), "settings.yml: the first line must be %YAML:1.0");
}

// The problem itself is worded by OpenCV, so only the line is checked.
TEST_F(SettingsTest, NamesTheLineOfASyntaxError)
{
    const std::string error = errorFor("%YAML:1.0\ncamera: 1\n\tpreview_width: 300\n");
    EXPECT_EQ(error.substr(0, error.find(':') + 1), "settings.yml line 3:") << error;
}

TEST(ShippedSettingsTest, MatchCodeDefaults)
{
    EXPECT_EQ(loadSettings(LIBERO_SETTINGS_FILE), Settings{});
}

} // namespace
} // namespace libero
