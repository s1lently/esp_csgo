#pragma once

#include <windows.h>

void check_error(bool state, const char* str = nullptr) {
    if (state) return;
    char buffer[1024 * 2];
    wsprintf(buffer, "error:%s", str);
    MessageBox(nullptr, buffer, nullptr, MB_OK | MB_ICONHAND);
    exit(-1);
}