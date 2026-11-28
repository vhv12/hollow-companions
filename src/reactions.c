#include "miso.h"

enum {
    KEY_DURATION = 172, MOUSE_DURATION = 520, MOTION_DURATION = 144, CLICK_DURATION = 180,
    ANIMATION_STEP = 16, REACH_DURATION = MISO_REACH_STEPS * ANIMATION_STEP,
};

static int key_cell(unsigned scan, int extended) {
    if (extended) return 55;
    switch (scan) {
        case 0x01:  /* Escape */
        case 0x29: return 0;  /* Grave accent */
        case 0x0e: return 13; /* Backspace */
        case 0x0f: return 14; /* Tab */
        case 0x2b: return 27; /* Backslash */
        case 0x1c: return 41; /* Enter */
        case 0x3a: return 28; /* Caps Lock */
        case 0x2a:
        case 0x1d:
        case 0x38: return 42; /* Left modifiers */
        case 0x56: return 53; /* ISO extra key */
        case 0x36: return 54; /* Right Shift */
        case 0x39: return 56; /* Space */
        default: break;
    }

    /* Set 1 make codes locate physical key positions independently of layout. */
    if (scan >= 0x02 && scan <= 0x0d) return (int)scan - 1;
    if (scan >= 0x10 && scan <= 0x1b) return 15 + (int)scan - 0x10;
    if (scan >= 0x1e && scan <= 0x28) return 29 + (int)scan - 0x1e;
    if (scan >= 0x2c && scan <= 0x35) return 43 + (int)scan - 0x2c;
    return scan >= 0x47 ? 55 : 0;
}

static int key_hand(int cell) {
    return cell != 56 && cell % 14 >= (cell < 14 ? 7 : 6) ? RIGHT : LEFT;
}

static int recent(uint64_t time, uint64_t now, uint64_t duration) {
    return time != 0 && now - time < duration;
}

static int approach(int current, int target, int amount) {
    if (target > current + amount) return current + amount;
    if (target < current - amount) return current - amount;
    return target;
}

static int mouse_pixels(int position) {
    return (position + (position < 0 ? -ANIMATION_STEP / 2 : ANIMATION_STEP / 2)) / ANIMATION_STEP;
}

void miso_reset(MisoState *state, uint64_t now) {
#if defined(MISO_WINDOWS) && !defined(_WIN32)
    /* The freestanding Windows build has no C runtime for the large key table. */
    volatile unsigned char *bytes = (volatile unsigned char *)state;
    for (unsigned i = 0; i < sizeof(*state); ++i)
        bytes[i] = 0;
#else
    *state = (MisoState){0};
#endif
    state->started = now;
    state->last_activity = now;
    state->animated_at = now;
}

void miso_press(MisoState *state, uint64_t now, unsigned scan, int extended) {
    int cell = key_cell(scan, extended);
    state->last_activity = now;
    state->key[key_hand(cell)] = (Tap){ .cell = cell, .time = now };
}

#ifdef MISO_WINDOWS_MOTION
void miso_key_event(MisoState *state, uint64_t now, unsigned scan, int extended, int down) {
    if (scan >= 256) return;
    unsigned id = scan + (extended ? 256 : 0);
    int cell = key_cell(scan, extended);
    int hand = key_hand(cell);
    Tap *tap = &state->key[hand];
    state->last_activity = now;

    if (down) {
        if (state->held_keys[id]) return;
        state->held_keys[id] = now + 1;
        state->selected[hand] = id;
        *tap = (Tap){ .cell = cell, .time = now, .held = 1 };
        return;
    }

    state->held_keys[id] = 0;
    if (!tap->held || state->selected[hand] != id) return;
    uint64_t newest = 0;
    for (unsigned candidate = 0; candidate < 512; ++candidate) {
        uint64_t pressed = state->held_keys[candidate];
        if (pressed <= newest) continue;
        int candidate_cell = key_cell(candidate % 256, candidate >= 256);
        if (key_hand(candidate_cell) != hand) continue;
        newest = pressed;
        state->selected[hand] = candidate;
        cell = candidate_cell;
    }
    if (newest) {
        *tap = (Tap){ .cell = cell, .time = now, .held = 1 };
    } else {
        tap->held = 0;
        /* Give short taps time to reach the key before lifting the paw. */
        uint64_t contact = tap->time + 64;
        tap->released = now > contact ? now : contact;
    }
}

void miso_set_mouse_buttons(MisoState *state, uint64_t now, int down, int up) {
    state->mouse_buttons = (state->mouse_buttons | down) & ~up;
    if (down || up) miso_mouse(state, now, 0, 0, down);
}

void miso_set_gaze(MisoState *state, int x, int y) {
    state->gaze_target_x = approach(0, x, MISO_GAZE_X) * ANIMATION_STEP;
    state->gaze_target_y = approach(0, y, MISO_GAZE_Y) * ANIMATION_STEP;
}
#endif

void miso_mouse(MisoState *state, uint64_t now, int dx, int dy, int buttons) {
    state->last_activity = state->mouse_time = now;
    if (dx || dy) {
        state->motion_time = now;
        state->mouse_target_x = ((dx > 0) - (dx < 0)) * MISO_MOUSE_X * ANIMATION_STEP;
        state->mouse_target_y = ((dy > 0) - (dy < 0)) * MISO_MOUSE_Y * ANIMATION_STEP;
    }
    if (buttons & 1) state->click_time[LEFT] = now;
    if (buttons & 2) state->click_time[RIGHT] = now;
}

MisoVisual miso_visual(MisoState *state, uint64_t now) {
    MisoVisual result = {0};
    result.key[LEFT] = -1;
    result.key[RIGHT] = -1;
    uint64_t elapsed = now - state->animated_at;
    int step = elapsed < REACH_DURATION ? (int)elapsed : REACH_DURATION;
    state->animated_at = now;

    int engaged = 0;
#ifdef MISO_WINDOWS_MOTION
    engaged = state->key[LEFT].held || state->key[RIGHT].held || state->mouse_buttons;
#endif
    if (!engaged && now - state->last_activity >= MISO_IDLE_MS) {
        uint64_t sleep_time = now - state->last_activity - MISO_IDLE_MS;
        int breath = (int)(sleep_time % 1920);
        if (breath > 960) breath = 1920 - breath;
        state->reach = state->mouse_x = state->mouse_y = 0;
        result.asleep = 1;
        result.eyes = EYES_SLEEP;
        result.head_y = 2 + breath / 300;
        result.dreams = (int)((sleep_time / 380) % 4);
        return result;
    }

    for (int hand = LEFT; hand <= RIGHT; ++hand) {
        const Tap *tap = &state->key[hand];
#ifdef MISO_WINDOWS_MOTION
        if (tap->held || (tap->released && now < tap->released + 48)) {
            int age = now - tap->time < 48 ? (int)(now - tap->time) : 48;
            int tapping = age < 48 ? 1 + age / 12 : MISO_TAP_STEPS;
            if (!tap->held && now >= tap->released)
                tapping = MISO_TAP_STEPS - (int)(now - tap->released) / 12;
            result.tap[hand] = tapping;
            result.key[hand] = tap->cell;
            continue;
        }
        if (tap->released) continue;
#endif
        if (recent(tap->time, now, KEY_DURATION)) {
            int age = (int)(now - tap->time);
            int tap_step = age < 48 ? 1 + age / 12 : (KEY_DURATION - age + 17) / 18;
            result.tap[hand] = tap_step < MISO_TAP_STEPS ? tap_step : MISO_TAP_STEPS;
            result.key[hand] = tap->cell;
        }
    }

    result.mouse = recent(state->mouse_time, now, MOUSE_DURATION);
#ifdef MISO_WINDOWS_MOTION
    result.mouse = result.mouse || state->mouse_buttons;
#endif
    int on_mouse = result.mouse &&
        (result.key[RIGHT] < 0 || state->mouse_time >= state->key[RIGHT].time);
#ifdef MISO_WINDOWS_MOTION
    /* A held mouse button keeps the paw at the mouse while the left paw types. */
    on_mouse = on_mouse || state->mouse_buttons;
#endif
    int move_mouse = on_mouse && state->reach == REACH_DURATION &&
        recent(state->motion_time, now, MOTION_DURATION);

    int return_step = !on_mouse && result.key[RIGHT] >= 0 ? step * 3 : step;
    state->mouse_x = approach(state->mouse_x, move_mouse ? state->mouse_target_x : 0, return_step);
    state->mouse_y = approach(state->mouse_y, move_mouse ? state->mouse_target_y : 0, return_step);
    /* Return the mouse to center with the paw still on it before retracting. */
    if (on_mouse || (!state->mouse_x && !state->mouse_y))
        state->reach = approach(state->reach, on_mouse ? REACH_DURATION : 0, return_step);

    result.reach = (state->reach + ANIMATION_STEP / 2) / ANIMATION_STEP;
    result.mouse_x = mouse_pixels(state->mouse_x);
    result.mouse_y = mouse_pixels(state->mouse_y);
    if (recent(state->click_time[LEFT], now, CLICK_DURATION)) result.buttons |= 1;
    if (recent(state->click_time[RIGHT], now, CLICK_DURATION)) result.buttons |= 2;
    result.head_x = result.mouse_x / 2;
    result.head_y = result.reach >= MISO_REACH_STEPS / 2 || result.tap[LEFT] == MISO_TAP_STEPS
        || result.tap[RIGHT] == MISO_TAP_STEPS;
    if ((now - state->started) % 4200 >= 4060) {
        result.eyes = EYES_BLINK;
    } else if (result.mouse_x) {
        result.eyes = result.mouse_x < 0 ? EYES_LEFT : EYES_RIGHT;
    }
#ifdef MISO_WINDOWS_MOTION
    result.buttons |= state->mouse_buttons;
    state->gaze_x = approach(state->gaze_x, state->gaze_target_x, step / 2);
    state->gaze_y = approach(state->gaze_y, state->gaze_target_y, step / 2);
    result.gaze_x = mouse_pixels(state->gaze_x);
    result.gaze_y = mouse_pixels(state->gaze_y);
    /* Keep the shoulder fixed as the face leans toward the desk. */
    result.head_x += result.gaze_x;
    result.head_y += result.gaze_y > 0 ? result.gaze_y : 0;
#endif
    return result;
}

int miso_visual_equal(const MisoVisual *first, const MisoVisual *second) {
    return first->tap[LEFT] == second->tap[LEFT] && first->tap[RIGHT] == second->tap[RIGHT]
        && first->key[LEFT] == second->key[LEFT] && first->key[RIGHT] == second->key[RIGHT]
        && first->eyes == second->eyes && first->asleep == second->asleep && first->reach == second->reach
        && first->mouse == second->mouse && first->buttons == second->buttons
        && first->mouse_x == second->mouse_x && first->mouse_y == second->mouse_y
        && first->head_x == second->head_x && first->head_y == second->head_y
#ifdef MISO_WINDOWS_MOTION
        && first->gaze_x == second->gaze_x && first->gaze_y == second->gaze_y && first->coat == second->coat
#endif
        && first->dreams == second->dreams;
}
