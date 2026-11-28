#pragma once
#include <windows.h>
#include "scene.hpp"

namespace keyboard {
bool start(HINSTANCE instance);
void stop();
HWND window();
void enable(bool on);
Keys snapshot(int layoutMode);
}
