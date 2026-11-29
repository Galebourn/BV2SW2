#pragma once

#ifdef BLOBBY_SWITCH2
#include <string>
#include <vector>
#include <switch.h>

enum class SwitchKeyboardResult { Accepted, Cancelled, Unavailable };

inline SwitchKeyboardResult editSwitchName(std::string& name, const char* title, unsigned limit)
{
    SwkbdConfig keyboard{};
    if (R_FAILED(swkbdCreate(&keyboard, 0)))
        return SwitchKeyboardResult::Unavailable;

    std::vector<char> text(limit * 4 + 1);
    swkbdConfigMakePresetDefault(&keyboard);
    swkbdConfigSetHeaderText(&keyboard, title);
    swkbdConfigSetInitialText(&keyboard, name.c_str());
    swkbdConfigSetStringLenMax(&keyboard, limit);
    const auto result = swkbdShow(&keyboard, text.data(), text.size());
    swkbdClose(&keyboard);
    if (R_FAILED(result))
        return SwitchKeyboardResult::Cancelled;

    name = text.data();
    return SwitchKeyboardResult::Accepted;
}
#endif
