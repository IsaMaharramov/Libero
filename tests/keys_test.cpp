#include "app/keys.hpp"

#include <gtest/gtest.h>

namespace libero
{
namespace
{

// GTK reports the state of the modifier keys above the key, such as Num Lock.
constexpr int kNumLock = 0x10 << 16;

TEST(KeysTest, ReadsTheKeysOfEveryWindowSystem)
{
    EXPECT_EQ(readKey(27), PreviewKey::Escape);
    EXPECT_EQ(readKey(27 | kNumLock), PreviewKey::Escape);
    EXPECT_EQ(readKey(13), PreviewKey::Enter);
    EXPECT_EQ(readKey('s'), PreviewKey::Settings);
    EXPECT_EQ(readKey('S' | kNumLock), PreviewKey::Settings);
    EXPECT_EQ(readKey('r'), PreviewKey::Record);
    EXPECT_EQ(readKey('R'), PreviewKey::Record);

    EXPECT_EQ(readKey(0x260000), PreviewKey::Up);
    EXPECT_EQ(readKey(0xff54 | kNumLock), PreviewKey::Down);
    EXPECT_EQ(readKey(0xf702), PreviewKey::Left);
}

// cv::waitKey keeps only the lowest byte, which made GTK's right arrow an S.
TEST(KeysTest, TheRightArrowIsNoS)
{
    EXPECT_EQ(readKey(0xff53), PreviewKey::Right);
    EXPECT_EQ(readKey(0xf703), PreviewKey::Right);
}

// The keys labelled S and R type ы and к on a Russian layout.
TEST(KeysTest, ReadsTheLettersOfARussianLayout)
{
    for (const int yeru : {0x6d9, 0x6f9 | kNumLock, 0x44b, 0x42b})
        EXPECT_EQ(readKey(yeru), PreviewKey::Settings);
    for (const int ka : {0x6cb, 0x6eb | kNumLock, 0x43a, 0x41a})
        EXPECT_EQ(readKey(ka), PreviewKey::Record);
}

TEST(KeysTest, OtherKeysAndNoKeyMeanNothing)
{
    EXPECT_EQ(readKey(-1), PreviewKey::None);
    EXPECT_EQ(readKey('x'), PreviewKey::None);
    EXPECT_EQ(readKey(0x700000), PreviewKey::None);
}

} // namespace
} // namespace libero
