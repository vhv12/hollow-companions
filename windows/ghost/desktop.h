#pragma once
#include <stdint.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NAME L"Hollow Companions"
#define CLASS_NAME L"HollowCompanionsOverlay"
#define SETTINGS_KEY L"Software\\HollowCompanions"
#define INSTANCE_NAME L"Local\\HollowCompanions.MainInstance"
#define QUIT_LABEL L"Quit Hollow Companions"

enum { GHOST_TILT = 1, GHOST_PAUSED = 2, GHOST_US = 4, GHOST_ARABIC = 8, HORNET_SELECTED = 16, GHOST_LAYOUT = GHOST_US | GHOST_ARABIC };
static inline int pet_option(int option) {
    if ((option & GHOST_LAYOUT) == GHOST_LAYOUT) option &= ~GHOST_LAYOUT;
    return option & (GHOST_TILT | GHOST_PAUSED | GHOST_LAYOUT | HORNET_SELECTED);
}
static inline int pet_starts_enabled(int option) { return !(option & GHOST_PAUSED); }
static inline int pet_save_enabled(int option, int enabled) {
    return enabled ? option & ~GHOST_PAUSED : option | GHOST_PAUSED;
}
int pet_init(HINSTANCE instance);
void pet_finish(void);
HWND pet_keyboard_window(HWND overlay);
void pet_reset(int enabled, uint64_t now);
uint64_t pet_motion_time(void);
void pet_look(int dx, int dy, int width, int height);
void pet_mouse(uint64_t now, int dx, int dy, int down, int up, int action);
/* The Ghost keyboard has its own message window and checks the focused field there. */
static inline void pet_key(uint64_t now, const RAWKEYBOARD *key) { (void)now; (void)key; }
int pet_paint(uint32_t *pixels, int width, int height, int option, int force, uint64_t now);
void pet_menu(HMENU menu, int option);
int pet_menu_choice(UINT selected, int *option);

#ifdef __cplusplus
}
#endif
