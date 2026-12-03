#pragma once
#include <windows.h>

class InputSim {
public:
    static void Press(char key) {
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = static_cast<WORD>(key);
        SendInput(1, &in, sizeof(INPUT));
        in.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &in, sizeof(INPUT));
    }
    static void PressItem(int slot) {
        if (slot < 1 || slot > 6) return;
        Press(static_cast<char>('0' + slot));
    }
};
