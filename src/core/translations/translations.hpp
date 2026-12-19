#pragma once

#include <span>
#include <string_view>

namespace libero
{

// A text of the app and how a language says it.
struct Translation
{
    std::string_view english;
    std::string_view text;
};

// The texts of the preview and the Windows settings window in each language. A
// test checks that each has every text the app shows, and nothing else.
std::span<const Translation> azerbaijani();
std::span<const Translation> turkish();
std::span<const Translation> russian();
std::span<const Translation> french();

} // namespace libero
