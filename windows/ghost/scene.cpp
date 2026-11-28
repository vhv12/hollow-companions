#include "scene.hpp"
#include "centers.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float upper = 24, lower = 24, reach = upper + lower;
constexpr Vec2 shoulders[] = {{118,154}, {170,154}};
constexpr Vec2 rest[] = {{111,182}, {177,182}};
float limit(float x, float lo, float hi) { return std::clamp(x, lo, hi); }
float rounded(float x) { return std::round(x * 8) / 8; }
Vec2 rounded(Vec2 p) { return {rounded(p.x), rounded(p.y)}; }

float follow(float value, float target, float elapsed, float decay) {
    float result = target + (value - target) * std::exp(-elapsed / decay);
    return std::abs(result - target) < 0.12f ? target : result;
}

Arm solve(int side, Vec2 body, Vec2 grip) {
    Vec2 s{shoulders[side].x + body.x, shoulders[side].y + body.y};
    float vx = grip.x - s.x, vy = grip.y - s.y;
    float length = std::hypot(vx, vy);
    float ux = length ? vx / length : 0, uy = length ? vy / length : 1;
    float d = limit(length, lower - upper + 0.01f, reach - 0.01f);
    float along = (upper * upper - lower * lower + d * d) / (2 * d);
    float across = std::sqrt(std::max(0.f, upper * upper - along * along)) * (side ? -1 : 1);
    return {rounded(s), rounded({s.x + along * ux - across * uy, s.y + along * uy + across * ux}),
            rounded({s.x + d * ux, s.y + d * uy})};
}

bool recent(uint64_t now, uint64_t time, uint64_t interval) {
    return time != 0 && now >= time && now - time < interval;
}
bool same(Vec2 a, Vec2 b) { return a.x == b.x && a.y == b.y; }
}

bool Frame::operator==(const Frame &b) const {
    if (!same(body,b.body) || !same(head,b.head) || !same(mouse,b.mouse) || angle != b.angle ||
        hornet != b.hornet || eyes != b.eyes || cloak != b.cloak || mousePose != b.mousePose || dream != b.dream || arabic != b.arabic)
        return false;
    for (int i = 0; i < 2; ++i) {
        if (!same(arms[i].shoulder,b.arms[i].shoulder) || !same(arms[i].elbow,b.arms[i].elbow) ||
            !same(arms[i].hand,b.arms[i].hand) || lights[i] != b.lights[i] || labels[i] != b.labels[i])
            return false;
    }
    return true;
}

void Motion::mouseEvent(uint64_t now, int dx, int dy, int down, int up, bool action) {
    if (!dx && !dy && !down && !up && !action) return;
    mouseTime = now;
    buttons = (buttons | down) & ~up;
    if (dx || dy) {
        movement = now;
        direction = {4.f * ((dx > 0) - (dx < 0)), 2.f * ((dy > 0) - (dy < 0))};
    }
    if (down & 1) click[0] = now;
    if (down & 2) click[1] = now;
}

Frame Motion::sample(uint64_t now, const Keys &keys, bool tilt) {
    Frame f;
    float dt = static_cast<float>(now - animated);
    animated = now;
    uint64_t activeAt = std::max({started, mouseTime, keys.activity});
    bool asleep = now >= activeAt + 20000 && !buttons && !keys.hands[0].held && !keys.hands[1].held;
    bool active[2]{};
    Vec2 targets[2]{};
    for (int i = 0; i < 2; ++i) {
        const Tap &tap = keys.hands[i];
        if (tap.cell < 0 || asleep || (!tap.held && now >= tap.until)) continue;
        active[i] = true;
        f.lights[i] = tap.cell;
        f.labels[i] = tap.glyph;
        targets[i] = keyCenters[tap.cell];
    }
    bool pointer = !keys.pressed || mouseTime > keys.pressed;
    bool onMouse = !asleep && (buttons || (recent(now, mouseTime, 430) && (!active[1] || pointer)));
    bool moving = onMouse && recent(now, movement, 160);
    mouse.x = follow(mouse.x, moving ? direction.x : 0, dt, 50);
    mouse.y = follow(mouse.y, moving ? direction.y : 0, dt, 50);
    f.mouse = {std::round(mouse.x), std::round(mouse.y)};
    bool left = (buttons & 1) || recent(now, click[0], 160);
    bool right = (buttons & 2) || recent(now, click[1], 160);
    if (onMouse) {
        active[1] = true;
        targets[1] = {200 + f.mouse.x + 1.5f * (int(right) - int(left)),
                      185 + f.mouse.y + int(left || right)};
    }
    Vec2 lean{};
    if (onMouse) lean = {2.5f, 1};
    else if ((active[0] || active[1]) && keys.lastCell >= 0)
        lean = {limit((keyCenters[keys.lastCell].x - 139) * .05f, -2.5f, 2.5f), 1};
    body.x = follow(body.x, lean.x, dt, (active[0] || active[1]) ? 34 : 75);
    body.y = follow(body.y, lean.y, dt, 40);
    f.body = rounded(body);
    for (int i = 0; i < 2; ++i) {
        if (!active[i])
            targets[i] = {rest[i].x + body.x + (asleep ? (i ? 3 : -3) : 0), rest[i].y + body.y + (asleep ? 2 : 0)};
        grip[i].x = follow(grip[i].x, targets[i].x, dt, 24);
        grip[i].y = follow(grip[i].y, targets[i].y, dt, 24);
        f.arms[i] = solve(i, body, grip[i]);
    }

    bool writing = !pointer && keys.lastCell >= 0 &&
        (f.lights[0] >= 0 || f.lights[1] >= 0 || recent(now, keys.pressed, 340));
    Vec2 aim{};
    float tiltTarget = 0;
    if (writing) {
        aim = {limit((keyCenters[keys.lastCell].x - 139 - body.x) / 90, -1, 1), 1};
        if (tilt) tiltTarget = 2 * aim.x;
    } else if (!asleep && pointer) {
        aim = look;
        tiltTarget = 3.5f * aim.x;
    }
    turn.x = follow(turn.x, aim.x, dt, 85);
    turn.y = follow(turn.y, aim.y, dt, 85);
    roll = follow(roll, asleep ? -3 : tiltTarget, dt, writing && !tilt ? 32 : 85);
    uint64_t age = now - started;
    float breath = (1.f - std::cos((age % 2600) * (6.2831853f / 2600))) / 2;
    f.head = {f.body.x + std::round(3 * turn.x), f.body.y + std::round(2.8f * turn.y + breath + (asleep ? 2 : 0))};
    f.angle = std::round(roll * 4) / 4;
    f.eyes = asleep ? 3 : turn.x < -0.26f ? 1 : turn.x > 0.26f ? 2 : 0;
    constexpr int breezes[] = {0, 1, 2, 1};
    f.cloak = asleep ? 3 : breezes[(age / 300) % 4];
    f.mousePose = (left || right) ? 1 + int(left) + 2 * int(right) : int(onMouse);
    if (asleep) {
        int phase = static_cast<int>(((now - activeAt - 20000) / 380) % 4);
        if (phase < 3) f.dream = phase;
    }
    f.arabic = keys.arabic;
    return f;
}
