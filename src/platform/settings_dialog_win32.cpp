#include "platform/settings_dialog.hpp"
#include "platform/settings_dialog_ids.h"
#include "platform/settings_fields.hpp"
#include "platform/win32_preview.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <exception>
#include <string>
#include <string_view>
#include <utility>

namespace libero::platform
{
namespace
{

const COLORREF kErrorColor = RGB(196, 43, 28);

// What the open window edits.
struct Edit
{
    std::filesystem::path file;
    Settings settings;
};

// A message about settings.yml keys, worded the way the fields are labelled:
// "wink_gap_ms must be at least 300" becomes "Wink gap (ms) must be at least 300".
std::string labelled(std::string message)
{
    for (const auto& [from, to] : {std::pair{"auto_scroll", "auto-scroll"}, std::pair{"_ms", " (ms)"}})
    {
        for (auto at = message.find(from); at != std::string::npos; at = message.find(from, at))
            message.replace(at, std::string_view(from).size(), to);
    }
    std::ranges::replace(message, '_', ' ');
    if (!message.empty())
        message.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(message.front())));
    return message;
}

// Shows what is wrong below the fields and moves to the field it is about.
void showError(HWND dialog, const std::string& message)
{
    SetDlgItemTextA(dialog, IDC_ERROR, labelled(message).c_str());
    if (const int control = fieldNamedIn(message))
        SendMessageW(dialog, WM_NEXTDLGCTL, reinterpret_cast<WPARAM>(GetDlgItem(dialog, control)), TRUE);
}

void save(HWND dialog, bool runSetup)
{
    const auto& edit = *reinterpret_cast<const Edit*>(GetWindowLongPtrW(dialog, DWLP_USER));
    try
    {
        Settings settings = readFields(dialog, edit.settings);
        settings.runSetup = settings.runSetup || runSetup;
        checkSettings(settings);
        saveSettings(edit.file, settings);
        EndDialog(dialog, IDOK);
    }
    catch (const std::exception& error)
    {
        showError(dialog, error.what());
    }
}

// The error line is red, so it stands out from the labels.
INT_PTR colorError(HWND dialog, HDC context, HWND control)
{
    if (control != GetDlgItem(dialog, IDC_ERROR))
        return FALSE;
    SetTextColor(context, kErrorColor);
    SetBkColor(context, GetSysColor(COLOR_BTNFACE));
    return reinterpret_cast<INT_PTR>(GetSysColorBrush(COLOR_BTNFACE));
}

INT_PTR CALLBACK dialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
        SetWindowLongPtrW(dialog, DWLP_USER, lParam);
        translateTexts(dialog);
        showFields(dialog, reinterpret_cast<const Edit*>(lParam)->settings);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
        case IDC_RUN_SETUP:
            save(dialog, LOWORD(wParam) == IDC_RUN_SETUP);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        default:
            return FALSE;
        }
    case WM_CTLCOLORSTATIC:
        return colorError(dialog, reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam));
    default:
        return FALSE;
    }
}

} // namespace

bool showSettingsDialog(const std::string& owner, const std::filesystem::path& file, const Settings& settings)
{
    Edit edit{file, settings};
    DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_SETTINGS), findPreview(owner), dialogProc,
                    reinterpret_cast<LPARAM>(&edit));
    return true;
}

} // namespace libero::platform
