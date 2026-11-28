#include "win32.h"
#include <stdint.h>

static const WCHAR SETTINGS_VALUE[] = L"WindowSettings";

enum {
    TIMER = 1, TIMER_MS = 16, RESET_POSITION = 10, TOGGLE_REACTIONS, EXIT_PET,
    SIZE_SMALL, SIZE_MEDIUM, SIZE_LARGE, EXTRA_FIRST,
};

typedef struct {
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t option;
} Settings;

typedef struct {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    uint32_t *pixels;
    int width;
    int height;
} Surface;

static struct {
    Surface surface;
    Settings settings;
    POINT drag_offset;
    POINT previous_pointer;
    int has_pointer;
    int has_frame;
    int reactions;
    int dragging;
    int ready;
} app;

#ifdef GHOST_WINDOWS
#include "../windows/ghost/desktop.h"
#else
#include "windows_miso.h"
#endif

enum { CANVAS_WIDTH = 300, CANVAS_HEIGHT = 254 };

static void load_settings(void) {
    app.settings.size = SIZE_MEDIUM;
    app.settings.x = INT32_MIN;
    app.settings.y = 0;
    app.settings.option = 0;
    Settings settings = {0};
    DWORD size = sizeof(settings);
    LSTATUS status = RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, SETTINGS_VALUE, RRF_RT_REG_BINARY, NULL, &settings, &size);
    if (status == ERROR_SUCCESS && (size == sizeof(settings) || size == sizeof(settings) - sizeof(settings.option))
        && settings.size >= SIZE_SMALL && settings.size <= SIZE_LARGE) {
        settings.option = pet_option(settings.option);
        app.settings = settings;
    }
}

static void save_settings(HWND window) {
    RECT rect;
    if (GetWindowRect(window, &rect)) {
        app.settings.x = rect.left;
        app.settings.y = rect.top;
        RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, SETTINGS_VALUE, REG_BINARY, &app.settings, sizeof(app.settings));
    }
}

static int clamp(int value, int lower, int upper) {
    if (upper < lower || value < lower) return lower;
    return value > upper ? upper : value;
}

static RECT work_area(HMONITOR monitor) {
    MONITORINFO info = {0};
    info.cbSize = sizeof(info);
    if (GetMonitorInfoW(monitor, &info)) return info.rcWork;
    RECT rect = { 0, 0, 1024, 768 };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rect, 0);
    return rect;
}

static void move_pet(HWND window, int x, int y, RECT area) {
    /* Keep the pet's visible desk inside the work area. */
    x = clamp(x, area.left, area.right - app.surface.width);
    y = clamp(y, area.top, area.bottom - app.surface.height);
    SetWindowPos(window, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

static void release_surface(Surface *surface) {
    if (surface->previous) SelectObject(surface->dc, surface->previous);
    if (surface->bitmap) DeleteObject(surface->bitmap);
    if (surface->dc) DeleteDC(surface->dc);
    *surface = (Surface){0};
}

static int size_surface(HWND window) {
    static const int sizes[] = { 224, CANVAS_WIDTH, 380 };
    UINT dpi = GetDpiForWindow(window);
    if (!dpi) dpi = 96;
    int width = clamp(sizes[app.settings.size - SIZE_SMALL] * (int)dpi / 96, 160, 900);
    int height = (width * CANVAS_HEIGHT + CANVAS_WIDTH / 2) / CANVAS_WIDTH;
    if (app.surface.width == width && app.surface.height == height) return 1;

    Surface surface = {0};
    surface.dc = CreateCompatibleDC(NULL);
    if (!surface.dc) return 0;
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = NULL;
    surface.bitmap = CreateDIBSection(surface.dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!surface.bitmap || !pixels) {
        release_surface(&surface);
        return 0;
    }
    surface.previous = SelectObject(surface.dc, surface.bitmap);
    if (!surface.previous) {
        release_surface(&surface);
        return 0;
    }
    surface.pixels = pixels;
    surface.width = width;
    surface.height = height;
    release_surface(&app.surface);
    app.surface = surface;
    app.has_frame = 0;
    return 1;
}

static void update_pointer(HWND window, uint64_t now) {
    POINT cursor;
    RECT rect;
    if (!GetCursorPos(&cursor)) {
        if (app.has_pointer) {
            app.has_pointer = 0;
            pet_reset(app.reactions, now);
        }
        return;
    }
    if (!GetWindowRect(window, &rect)) return;
    if (app.has_pointer && now - pet_motion_time() >= TIMER_MS) {
        int dx = cursor.x - app.previous_pointer.x;
        int dy = cursor.y - app.previous_pointer.y;
        /* Also react when the system pointer moved without relative raw input. */
        if (dx || dy) pet_mouse(now, dx, dy, 0, 0, 0);
    }
    app.previous_pointer = cursor;
    app.has_pointer = 1;

    int center_x = rect.left + app.surface.width * 139 / CANVAS_WIDTH;
    int center_y = rect.top + app.surface.height * 102 / CANVAS_HEIGHT;
    pet_look(cursor.x - center_x, cursor.y - center_y, app.surface.width, app.surface.height);
}

static int draw_frame(HWND window) {
    uint64_t now = GetTickCount64();
    if (app.reactions) update_pointer(window, now);
    int changed = pet_paint(app.surface.pixels, app.surface.width, app.surface.height,
                            app.settings.option, !app.has_frame, now);
    if (changed <= 0) return changed == 0;
    SIZE size = { app.surface.width, app.surface.height };
    POINT source = {0, 0};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL drawn = UpdateLayeredWindow(window, NULL, NULL, &size, app.surface.dc, &source, 0, &blend, ULW_ALPHA);
    app.has_frame = drawn;
    return drawn;
}

static int use_reactions(HWND window, int enable) {
    HWND target = enable ? window : NULL;
    DWORD flags = enable ? RIDEV_INPUTSINK : RIDEV_REMOVE;
    RAWINPUTDEVICE devices[] = {{1, 2, flags, target}, {1, 6, flags, enable ? pet_keyboard_window(window) : NULL}};
    if (!RegisterRawInputDevices(devices, 2, sizeof(devices[0]))) return 0;
    app.reactions = enable;
    app.has_pointer = 0;
    pet_reset(enable, GetTickCount64());
    return 1;
}

static void read_input(HRAWINPUT handle) {
    RAWINPUT input;
    UINT size = sizeof(input);
    UINT read = GetRawInputData(handle, RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER));
    if (read == (UINT)-1 || read < sizeof(input.header)) return;
    uint64_t now = GetTickCount64();
    if (input.header.dwType == RIM_TYPEKEYBOARD && read >= sizeof(input.header) + sizeof(RAWKEYBOARD)) {
        RAWKEYBOARD key = input.data.keyboard;
        if (key.MakeCode != 0xff && key.VKey != 0xff) {
            pet_key(now, &key);
        }
    } else if (input.header.dwType == RIM_TYPEMOUSE && read >= sizeof(input.header) + sizeof(RAWMOUSE)) {
        RAWMOUSE mouse = input.data.mouse;
        int dx = mouse.lLastX;
        int dy = mouse.lLastY;
        WORD buttons = mouse.usButtonFlags;
        WORD actions = RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_DOWN | RI_MOUSE_MIDDLE_BUTTON_DOWN
            | RI_MOUSE_BUTTON_4_DOWN | RI_MOUSE_BUTTON_5_DOWN | RI_MOUSE_WHEEL | RI_MOUSE_HWHEEL;
        int down = ((buttons & RI_MOUSE_LEFT_BUTTON_DOWN) != 0) | (((buttons & RI_MOUSE_RIGHT_BUTTON_DOWN) != 0) << 1);
        int up = ((buttons & RI_MOUSE_LEFT_BUTTON_UP) != 0) | (((buttons & RI_MOUSE_RIGHT_BUTTON_UP) != 0) << 1);
        if (mouse.usFlags & MOUSE_MOVE_ABSOLUTE) dx = dy = 0;
        pet_mouse(now, dx, dy, down, up, buttons & actions);
    }
}

static void reset_position(HWND window) {
    HMONITOR monitor = MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY);
    RECT area = work_area(monitor);
    move_pet(window, area.right - app.surface.width - 12, area.bottom - app.surface.height + 2, area);
}

static void fit_position(HWND window, int anchor_right) {
    RECT location;
    if (!GetWindowRect(window, &location)) return;
    RECT area = work_area(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST));
    int x = anchor_right ? location.right - app.surface.width : location.left;
    int y = anchor_right ? location.bottom - app.surface.height : location.top;
    move_pet(window, x, y, area);
}

static void open_menu(HWND window) {
    POINT cursor;
    if (!GetCursorPos(&cursor)) return;
    HMENU menu = CreatePopupMenu();
    HMENU sizes = CreatePopupMenu();
    if (!menu || !sizes) {
        if (menu) DestroyMenu(menu);
        if (sizes) DestroyMenu(sizes);
        return;
    }
    AppendMenuW(menu, MF_STRING | (app.reactions ? MF_CHECKED : 0), TOGGLE_REACTIONS, L"React to keyboard and mouse");
    AppendMenuW(sizes, MF_STRING | (app.settings.size == SIZE_SMALL ? MF_CHECKED : 0), SIZE_SMALL, L"Small");
    AppendMenuW(sizes, MF_STRING | (app.settings.size == SIZE_MEDIUM ? MF_CHECKED : 0), SIZE_MEDIUM, L"Medium");
    AppendMenuW(sizes, MF_STRING | (app.settings.size == SIZE_LARGE ? MF_CHECKED : 0), SIZE_LARGE, L"Large");
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)sizes, L"Size")) DestroyMenu(sizes);
    pet_menu(menu, app.settings.option);
    AppendMenuW(menu, MF_STRING, RESET_POSITION, L"Reset position");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, EXIT_PET, QUIT_LABEL);
    HWND previous = GetForegroundWindow();
    SetForegroundWindow(window);
    UINT selected = (UINT)TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, cursor.x, cursor.y, 0, window, NULL);
    PostMessageW(window, 0, 0, 0); /* Allows subsequent popup menus to close normally. */
    DestroyMenu(menu);
    if (previous && previous != window && GetForegroundWindow() == window) SetForegroundWindow(previous);

    if (selected == EXIT_PET) {
        DestroyWindow(window);
    } else if (selected == RESET_POSITION) {
        reset_position(window);
        save_settings(window);
    } else if (selected == TOGGLE_REACTIONS) {
        if (use_reactions(window, !app.reactions)) {
            int option = pet_save_enabled(app.settings.option, app.reactions);
            if (option != app.settings.option) {
                app.settings.option = option;
                save_settings(window);
            }
        } else MessageBoxW(window, L"Windows could not change input monitoring.", NAME, MB_OK | MB_ICONERROR);
    } else if (pet_menu_choice(selected, &app.settings.option)) {
        draw_frame(window);
        save_settings(window);
    } else if (selected >= SIZE_SMALL && selected <= SIZE_LARGE) {
        int previous_size = app.settings.size;
        app.settings.size = (int)selected;
        if (!size_surface(window)) {
            app.settings.size = previous_size;
            return;
        }
        fit_position(window, 1);
        draw_frame(window);
        save_settings(window);
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    POINT cursor;
    RECT rect;
    switch (message) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_INPUT:
            if (app.reactions) read_input((HRAWINPUT)lparam);
            return DefWindowProcW(window, message, wparam, lparam);
        case WM_TIMER:
            if (wparam == TIMER && app.ready) draw_frame(window);
            return 0;
        case WM_LBUTTONDOWN:
            /* Use the original press position even when subsequent mouse moves are already queued. */
            app.drag_offset = (POINT){ (int16_t)(uintptr_t)lparam, (int16_t)((uintptr_t)lparam >> 16) };
            app.dragging = 1;
            SetCapture(window);
            return 0;
        case WM_MOUSEMOVE:
            if (app.dragging && GetCursorPos(&cursor)) {
                if (!(wparam & MK_LBUTTON)) {
                    if (GetCapture() == window) ReleaseCapture();
                    app.dragging = 0;
                    save_settings(window);
                } else {
                    RECT area = work_area(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST));
                    move_pet(window, cursor.x - app.drag_offset.x, cursor.y - app.drag_offset.y, area);
                }
            }
            return 0;
        case WM_LBUTTONUP:
            if (app.dragging) {
                app.dragging = 0;
                if (GetCapture() == window) ReleaseCapture();
                save_settings(window);
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (app.dragging) {
                app.dragging = 0;
                save_settings(window);
            }
            return 0;
        case WM_RBUTTONUP:
            if (!app.dragging && app.ready) open_menu(window);
            return 0;
        case WM_DPICHANGED:
            if (app.ready && size_surface(window)) {
                const RECT *suggested = (const RECT *)lparam;
                RECT area = work_area(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST));
                move_pet(window, suggested->left, suggested->top, area);
                if (app.dragging && GetCursorPos(&cursor) && GetWindowRect(window, &rect)) {
                    app.drag_offset = (POINT){ cursor.x - rect.left, cursor.y - rect.top };
                }
                draw_frame(window);
            }
            return 0;
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            if (app.ready && !app.dragging) fit_position(window, 0);
            return 0;
        case WM_DESTROY:
            if (app.ready) save_settings(window);
            app.ready = 0;
            KillTimer(window, TIMER);
            if (app.reactions) use_reactions(window, 0);
            release_surface(&app.surface);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wparam, lparam);
    }
}

static int start_window(void) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    load_settings();
    HINSTANCE instance = GetModuleHandleW(NULL);
    HICON icon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    WNDCLASSEXW window_class = {0};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hIcon = icon;
    window_class.hIconSm = icon;
    window_class.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32649));
    window_class.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&window_class)) {
        MessageBoxW(NULL, L"Windows could not create the companion window.", NAME, MB_OK | MB_ICONERROR);
        return 1;
    }
    int is_positioned = app.settings.x != INT32_MIN;
    HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        CLASS_NAME, NAME, WS_POPUP, is_positioned ? app.settings.x : 0, is_positioned ? app.settings.y : 0,
        1, 1, NULL, NULL, instance, NULL);
    if (!window || !size_surface(window) || (pet_starts_enabled(app.settings.option) && !use_reactions(window, 1)) || !SetTimer(window, TIMER, TIMER_MS, NULL)) {
        MessageBoxW(NULL, L"The companion could not open its window or receive keyboard and mouse activity.", NAME, MB_OK | MB_ICONERROR);
        if (window) DestroyWindow(window);
        return 1;
    }
    if (is_positioned) fit_position(window, 0);
    else reset_position(window);
    if (!draw_frame(window)) {
        MessageBoxW(NULL, L"Windows could not show the transparent window.", NAME, MB_OK | MB_ICONERROR);
        DestroyWindow(window);
        return 1;
    }
    app.ready = 1;
    ShowWindow(window, SW_SHOWNOACTIVATE);
    MSG message;
    int status;
    while ((status = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return status < 0;
}

static int run(void) {
    HANDLE instance_lock = CreateMutexW(NULL, FALSE, INSTANCE_NAME);
    if (!instance_lock) {
        MessageBoxW(NULL, L"Windows could not start the desktop companion.", NAME, MB_OK | MB_ICONERROR);
        return 1;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(NULL, L"The companion is already on your desktop.", NAME, MB_OK | MB_ICONINFORMATION);
        CloseHandle(instance_lock);
        return 0;
    }
    int status = 1;
    if (pet_init(GetModuleHandleW(NULL))) {
        status = start_window();
    } else {
        MessageBoxW(NULL, L"The companion could not load its artwork or input service.", NAME, MB_OK | MB_ICONERROR);
    }
    pet_finish();
    CloseHandle(instance_lock);
    return status;
}

#if defined(_WIN32)
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, WCHAR *command_line, int show) {
    (void)instance;
    (void)previous;
    (void)command_line;
    (void)show;
    return run();
}
#else
void MisoEntry(void) {
    ExitProcess((UINT)run());
}
#endif
