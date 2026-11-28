/* Miso artwork and input behavior for the shared Win32 overlay. */
#include "miso.h"

static const WCHAR NAME[] = L"Miso Desktop";
static const WCHAR CLASS_NAME[] = L"MisoDesktopOverlay";
static const WCHAR SETTINGS_KEY[] = L"Software\\MisoDesktop";
static const WCHAR INSTANCE_NAME[] = L"Local\\MisoDesktop.MainInstance";
static const WCHAR QUIT_LABEL[] = L"Quit Miso";

static struct {
    MisoState state;
    MisoVisual frame;
    uint32_t pixels[MISO_WIDTH * MISO_HEIGHT];
} cat;

static int pet_init(HINSTANCE instance) { (void)instance; return 1; }
static void pet_finish(void) {}
static HWND pet_keyboard_window(HWND overlay) { return overlay; }
static int pet_option(int value) { return value >= 0 && value < MISO_COATS ? value : MISO_COAT_ORANGE; }
static int pet_starts_enabled(int option) { (void)option; return 1; }
static int pet_save_enabled(int option, int enabled) { (void)enabled; return option; }
static void pet_reset(int enabled, uint64_t now) { (void)enabled; miso_reset(&cat.state, now); }
static uint64_t pet_motion_time(void) { return cat.state.motion_time; }

static void pet_look(int dx, int dy, int width, int height) {
    miso_set_gaze(&cat.state, (int)((int64_t)dx * 10 / width), (int)((int64_t)dy * 6 / height));
}

static void pet_mouse(uint64_t now, int dx, int dy, int down, int up, int action) {
    miso_set_mouse_buttons(&cat.state, now, down, up);
    if (dx || dy || action) miso_mouse(&cat.state, now, dx, dy, 0);
}

static void pet_key(uint64_t now, const RAWKEYBOARD *key) {
    miso_key_event(&cat.state, now, key->MakeCode, key->Flags & (RI_KEY_E0 | RI_KEY_E1), !(key->Flags & RI_KEY_BREAK));
}

static int pet_paint(uint32_t *pixels, int width, int height, int option, int force, uint64_t now) {
    MisoVisual frame = miso_visual(&cat.state, now);
    frame.coat = option;
    if (!force && miso_visual_equal(&cat.frame, &frame)) return 0;
    miso_render(cat.pixels, &frame);
    miso_scale(pixels, width, height, cat.pixels);
    cat.frame = frame;
    return 1;
}

static void pet_menu(HMENU menu, int option) {
    HMENU coats = CreatePopupMenu();
    if (!coats) return;
    static const WCHAR *const coat_names[] = { L"Orange Tabby", L"Ash Gray", L"Mocha" };
    for (int coat = 0; coat < MISO_COATS; ++coat)
        AppendMenuW(coats, MF_STRING | (option == coat ? MF_CHECKED : 0),
                    EXTRA_FIRST + (UINT)coat, coat_names[coat]);
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)coats, L"Coat")) DestroyMenu(coats);
}

static int pet_menu_choice(UINT selected, int *option) {
    if (selected < EXTRA_FIRST || selected >= EXTRA_FIRST + MISO_COATS) return 0;
    *option = (int)(selected - EXTRA_FIRST);
    return 1;
}
