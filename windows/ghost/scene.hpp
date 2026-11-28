#pragma once
#include <array>
#include <cstdint>

struct Vec2 { float x, y; };
struct Arm { Vec2 shoulder, elbow, hand; };
using Glyph = std::array<wchar_t, 8>;

struct Tap {
    int cell = -1;
    bool held = false;
    uint64_t until = 0;
    Glyph glyph{};
};
struct Keys {
    Tap hands[2]{};
    uint64_t activity = 0, pressed = 0;
    int lastCell = -1;
    bool arabic = false;
};
struct Frame {
    Vec2 body{}, head{}, mouse{};
    float angle = 0;
    Arm arms[2]{};
    int lights[2] = {-1, -1};
    Glyph labels[2]{};
    int eyes = 0, cloak = 0, mousePose = 0, dream = -1;
    bool arabic = false;
    bool hornet = false;
    bool operator==(const Frame &other) const;
};
struct Motion {
    uint64_t started = 0, animated = 0, mouseTime = 0, movement = 0, click[2]{};
    int buttons = 0;
    Vec2 mouse{}, direction{}, look{}, body{}, turn{}, grip[2]{{111,182},{177,182}};
    float roll = 0;
    void mouseEvent(uint64_t now, int dx, int dy, int down, int up, bool action);
    Frame sample(uint64_t now, const Keys &keys, bool tilt);
};
