#include "core/key_press.hpp"

#include <gtest/gtest.h>

#include <optional>

namespace libero
{
namespace
{

using Key = KeyPress::Key;

TEST(KeyPressTest, ReadsANamedKey)
{
    EXPECT_EQ(parseKeyPress("space"), KeyPress{.key = Key::Space});
    EXPECT_EQ(parseKeyPress("esc"), KeyPress{.key = Key::Escape});
    EXPECT_EQ(parseKeyPress("return"), KeyPress{.key = Key::Enter});
}

TEST(KeyPressTest, ReadsLettersDigitsAndFunctionKeys)
{
    EXPECT_EQ(parseKeyPress("k"), (KeyPress{.key = Key::Character, .character = 'k'}));
    EXPECT_EQ(parseKeyPress("7"), (KeyPress{.key = Key::Character, .character = '7'}));
    EXPECT_EQ(parseKeyPress("f12"), (KeyPress{.key = Key::Function, .function = 12}));
}

TEST(KeyPressTest, ReadsHeldKeys)
{
    EXPECT_EQ(parseKeyPress("alt+left"), (KeyPress{.key = Key::Left, .alt = true}));
    EXPECT_EQ(parseKeyPress("ctrl+shift+tab"), (KeyPress{.key = Key::Tab, .ctrl = true, .shift = true}));
    EXPECT_EQ(parseKeyPress("cmd+left"), (KeyPress{.key = Key::Left, .super = true}));
}

TEST(KeyPressTest, IgnoresCaseAndSpaces)
{
    EXPECT_EQ(parseKeyPress("Ctrl + Page Down"), (KeyPress{.key = Key::PageDown, .ctrl = true}));
    EXPECT_EQ(parseKeyPress("K"), (KeyPress{.key = Key::Character, .character = 'k'}));
}

TEST(KeyPressTest, RejectsWhatNamesNoKey)
{
    for (const char* text : {"", "ctrl", "alt+", "+a", "a+b", "f0", "f13", "f1x", "spacebar", "ctrl+-"})
        EXPECT_EQ(parseKeyPress(text), std::nullopt) << text;
}

TEST(KeyPressTest, ReadsEveryCommonKey)
{
    for (const std::string_view key : kCommonKeys)
        EXPECT_TRUE(parseKeyPress(key).has_value()) << key;
}

} // namespace
} // namespace libero
