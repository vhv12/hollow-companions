#ifndef MISO_H
#define MISO_H

#include <stdint.h>

#define MISO_WIDTH 300
#define MISO_HEIGHT 254
#define MISO_IDLE_MS 20000
#define MISO_TAP_STEPS 4
#define MISO_REACH_STEPS 10
#define MISO_MOUSE_X 4
#define MISO_MOUSE_Y 2

#if defined(_WIN32) || defined(MISO_WINDOWS)
#define MISO_WINDOWS_MOTION 1
#define MISO_GAZE_X 3
#define MISO_GAZE_Y 2
enum { MISO_COAT_ORANGE, MISO_COAT_ASH, MISO_COAT_MOCHA, MISO_COATS };
#endif

enum { LEFT, RIGHT };
enum { EYES_OPEN, EYES_BLINK, EYES_LEFT, EYES_RIGHT, EYES_SLEEP };

typedef struct {
    int cell;
    uint64_t time;
#ifdef MISO_WINDOWS_MOTION
    uint64_t released;
    int held;
#endif
} Tap;

typedef struct {
    uint64_t last_activity;
    uint64_t started;
    uint64_t animated_at;
    uint64_t mouse_time;
    uint64_t motion_time;
    uint64_t click_time[2];
    int mouse_target_x;
    int mouse_target_y;
    int mouse_x;
    int mouse_y;
    int reach;
    Tap key[2];
#ifdef MISO_WINDOWS_MOTION
    uint64_t held_keys[512];
    unsigned selected[2];
    int mouse_buttons;
    int gaze_target_x, gaze_target_y;
    int gaze_x, gaze_y;
#endif
} MisoState;

typedef struct {
    int tap[2];
    int key[2];
    int reach;
    int eyes;
    int asleep;
    int mouse;
    int buttons;
    int mouse_x;
    int mouse_y;
    int head_x;
    int head_y;
    int dreams;
#ifdef MISO_WINDOWS_MOTION
    int gaze_x, gaze_y;
    int coat;
#endif
} MisoVisual;

void miso_reset(MisoState *state, uint64_t now);
void miso_press(MisoState *state, uint64_t now, unsigned scan, int extended);
void miso_mouse(MisoState *state, uint64_t now, int dx, int dy, int buttons);
#ifdef MISO_WINDOWS_MOTION
void miso_key_event(MisoState *state, uint64_t now, unsigned scan, int extended, int down);
void miso_set_mouse_buttons(MisoState *state, uint64_t now, int down, int up);
void miso_set_gaze(MisoState *state, int x, int y);
#endif
MisoVisual miso_visual(MisoState *state, uint64_t now);
int miso_visual_equal(const MisoVisual *first, const MisoVisual *second);
void miso_render(uint32_t *destination, const MisoVisual *visual);
void miso_scale(uint32_t *destination, int width, int height, const uint32_t *frame);

#endif
