#pragma once

#include "core/settings.hpp"

#include <windows.h>

#include <string_view>

namespace libero::platform
{

// Puts the settings window's texts in the language of the app. The template has
// them in English. It comes before showFields, as a key such as "up" would be
// translated too.
void translateTexts(HWND dialog);

// Fills the settings window's fields.
void showFields(HWND dialog, Settings settings);

// `settings` with the values the fields hold. Throws std::invalid_argument,
// naming the settings.yml key, for a field without a number.
Settings readFields(HWND dialog, Settings settings);

// The control of the field whose key comes first in `message`, or 0.
int fieldNamedIn(std::string_view message);

} // namespace libero::platform
