#ifndef MISO_WIN32_H
#define MISO_WIN32_H

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#else
/* The Linux build uses the Microsoft x64 calling convention. These are the
   Win32 SDK declarations used here, with fixed Windows-sized scalar types. */
#include <stddef.h>
#include <stdint.h>

#define CALLBACK
#define WINAPI

typedef int32_t BOOL, LONG, LSTATUS;
typedef uint32_t DWORD, UINT;
typedef uint16_t WORD, ATOM;
typedef uint8_t BYTE;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM, LRESULT;
typedef wchar_t WCHAR;
typedef void *HANDLE, *HWND, *HINSTANCE, *HICON, *HCURSOR, *HBRUSH, *HMENU, *HDC;
typedef void *HBITMAP, *HGDIOBJ, *HMONITOR, *HRAWINPUT, *HKEY, *DPI_AWARENESS_CONTEXT;

typedef struct { LONG x, y; } POINT;
typedef struct { LONG cx, cy; } SIZE;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD lPrivate; } MSG;
typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef struct {
    UINT cbSize, style;
    WNDPROC lpfnWndProc;
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    const WCHAR *lpszMenuName, *lpszClassName;
    HICON hIconSm;
} WNDCLASSEXW;
typedef struct { DWORD cbSize; RECT rcMonitor, rcWork; DWORD dwFlags; } MONITORINFO;
typedef struct { BYTE BlendOp, BlendFlags, SourceConstantAlpha, AlphaFormat; } BLENDFUNCTION;
typedef struct {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;
typedef struct { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO;
typedef struct { WORD usUsagePage, usUsage; DWORD dwFlags; HWND hwndTarget; } RAWINPUTDEVICE;
typedef struct { DWORD dwType, dwSize; HANDLE hDevice; WPARAM wParam; } RAWINPUTHEADER;
typedef struct {
    WORD usFlags;
    union { DWORD ulButtons; struct { WORD usButtonFlags, usButtonData; }; };
    DWORD ulRawButtons;
    LONG lLastX, lLastY;
    DWORD ulExtraInformation;
} RAWMOUSE;
typedef struct { WORD MakeCode, Flags, Reserved, VKey; UINT Message; DWORD ExtraInformation; } RAWKEYBOARD;
typedef struct { RAWINPUTHEADER header; union { RAWMOUSE mouse; RAWKEYBOARD keyboard; } data; } RAWINPUT;

_Static_assert(sizeof(WCHAR) == 2 && sizeof(WNDCLASSEXW) == 80, "Window declarations must use the Windows x64 ABI");
_Static_assert(sizeof(MSG) == 48 && sizeof(MONITORINFO) == 40 && sizeof(BITMAPINFOHEADER) == 40, "Unexpected Windows type layout");
_Static_assert(sizeof(RAWINPUT) == 48 && sizeof(RAWINPUTDEVICE) == 16 && sizeof(RAWKEYBOARD) == 16, "Unexpected raw input layout");
_Static_assert(offsetof(RAWMOUSE, usButtonFlags) == 4 && offsetof(RAWMOUSE, lLastX) == 12, "Unexpected mouse input layout");

#define MAKEINTRESOURCEW(number) ((const WCHAR *)(uintptr_t)(WORD)(number))
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((DPI_AWARENESS_CONTEXT)(intptr_t)-4)
#define HKEY_CURRENT_USER ((HKEY)(uintptr_t)(intptr_t)(LONG)0x80000001)
#define HWND_TOPMOST ((HWND)(intptr_t)-1)
#define TRUE 1
#define FALSE 0
#define CS_DBLCLKS 0x0008
#define WS_POPUP 0x80000000u
#define WS_EX_TOPMOST 0x00000008
#define WS_EX_TOOLWINDOW 0x00000080
#define WS_EX_LAYERED 0x00080000
#define WS_EX_NOACTIVATE 0x08000000
#define WM_DESTROY 0x0002
#define WM_SETTINGCHANGE 0x001A
#define WM_MOUSEACTIVATE 0x0021
#define WM_DISPLAYCHANGE 0x007E
#define WM_INPUT 0x00FF
#define WM_TIMER 0x0113
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONUP 0x0205
#define WM_CAPTURECHANGED 0x0215
#define WM_DPICHANGED 0x02E0
#define MK_LBUTTON 0x0001
#define MA_NOACTIVATE 3
#define SW_SHOWNOACTIVATE 4
#define SWP_NOSIZE 0x0001
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_NOOWNERZORDER 0x0200
#define MONITOR_DEFAULTTOPRIMARY 1
#define MONITOR_DEFAULTTONEAREST 2
#define SPI_GETWORKAREA 48
#define DIB_RGB_COLORS 0
#define BI_RGB 0
#define ULW_ALPHA 2
#define AC_SRC_OVER 0
#define AC_SRC_ALPHA 1
#define RIDEV_REMOVE 0x00000001
#define RIDEV_INPUTSINK 0x00000100
#define RID_INPUT 0x10000003
#define RIM_TYPEMOUSE 0
#define RIM_TYPEKEYBOARD 1
#define RI_KEY_BREAK 1
#define RI_KEY_E0 2
#define RI_KEY_E1 4
#define RI_MOUSE_LEFT_BUTTON_DOWN 0x0001
#define RI_MOUSE_LEFT_BUTTON_UP 0x0002
#define RI_MOUSE_RIGHT_BUTTON_DOWN 0x0004
#define RI_MOUSE_RIGHT_BUTTON_UP 0x0008
#define RI_MOUSE_MIDDLE_BUTTON_DOWN 0x0010
#define RI_MOUSE_BUTTON_4_DOWN 0x0040
#define RI_MOUSE_BUTTON_5_DOWN 0x0100
#define RI_MOUSE_WHEEL 0x0400
#define RI_MOUSE_HWHEEL 0x0800
#define MOUSE_MOVE_ABSOLUTE 1
#define MF_STRING 0
#define MF_CHECKED 8
#define MF_POPUP 0x10
#define MF_SEPARATOR 0x800
#define TPM_RIGHTBUTTON 2
#define TPM_NONOTIFY 0x80
#define TPM_RETURNCMD 0x100
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MB_ICONINFORMATION 0x40
#define REG_BINARY 3
#define RRF_RT_REG_BINARY 0x8
#define ERROR_SUCCESS 0
#define ERROR_ALREADY_EXISTS 183

/* Kernel32 */
extern HINSTANCE WINAPI GetModuleHandleW(const WCHAR *name);
extern HANDLE WINAPI CreateMutexW(void *attributes, BOOL initial_owner, const WCHAR *name);
extern BOOL WINAPI CloseHandle(HANDLE handle);
extern DWORD WINAPI GetLastError(void);
extern uint64_t WINAPI GetTickCount64(void);
extern void WINAPI ExitProcess(UINT code) __attribute__((noreturn));

/* User32 */
extern ATOM WINAPI RegisterClassExW(const WNDCLASSEXW *window_class);
extern HWND WINAPI CreateWindowExW(DWORD styles, const WCHAR *window_class, const WCHAR *title, DWORD style,
                                   int x, int y, int width, int height, HWND parent, HMENU menu, HINSTANCE instance, void *parameter);
extern int WINAPI MessageBoxW(HWND window, const WCHAR *message, const WCHAR *caption, UINT kind);
extern LRESULT WINAPI DefWindowProcW(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
extern BOOL WINAPI ShowWindow(HWND window, int command);
extern BOOL WINAPI DestroyWindow(HWND window);
extern BOOL WINAPI GetWindowRect(HWND window, RECT *rect);
extern BOOL WINAPI SetWindowPos(HWND window, HWND after, int x, int y, int width, int height, UINT flags);
extern BOOL WINAPI UpdateLayeredWindow(HWND window, HDC dest, const POINT *origin, const SIZE *size, HDC source,
                                       const POINT *source_origin, DWORD key, const BLENDFUNCTION *blend, DWORD flags);
extern HICON WINAPI LoadIconW(HINSTANCE instance, const WCHAR *name);
extern HCURSOR WINAPI LoadCursorW(HINSTANCE instance, const WCHAR *name);
extern int WINAPI GetMessageW(MSG *message, HWND window, UINT min, UINT max);
extern BOOL WINAPI TranslateMessage(const MSG *message);
extern LRESULT WINAPI DispatchMessageW(const MSG *message);
extern void WINAPI PostQuitMessage(int exit_code);
extern uintptr_t WINAPI SetTimer(HWND window, uintptr_t id, UINT interval, void *callback);
extern BOOL WINAPI KillTimer(HWND window, uintptr_t id);
extern BOOL WINAPI GetCursorPos(POINT *point);
extern HWND WINAPI SetCapture(HWND window);
extern BOOL WINAPI ReleaseCapture(void);
extern HWND WINAPI GetCapture(void);
extern BOOL WINAPI RegisterRawInputDevices(const RAWINPUTDEVICE *devices, UINT count, UINT size);
extern UINT WINAPI GetRawInputData(HRAWINPUT handle, UINT command, void *data, UINT *size, UINT header_size);
extern HMONITOR WINAPI MonitorFromPoint(POINT point, DWORD flags);
extern HMONITOR WINAPI MonitorFromWindow(HWND window, DWORD flags);
extern BOOL WINAPI GetMonitorInfoW(HMONITOR monitor, MONITORINFO *info);
extern BOOL WINAPI SystemParametersInfoW(UINT action, UINT parameter, void *data, UINT flags);
extern UINT WINAPI GetDpiForWindow(HWND window);
extern BOOL WINAPI SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT context);
extern HWND WINAPI GetForegroundWindow(void);
extern BOOL WINAPI SetForegroundWindow(HWND window);
extern HMENU WINAPI CreatePopupMenu(void);
extern BOOL WINAPI AppendMenuW(HMENU menu, UINT flags, uintptr_t item, const WCHAR *text);
extern BOOL WINAPI TrackPopupMenu(HMENU menu, UINT flags, int x, int y, int reserved, HWND window, const RECT *rect);
extern BOOL WINAPI DestroyMenu(HMENU menu);
extern BOOL WINAPI PostMessageW(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

/* Gdi32 and Advapi32 */
extern HDC WINAPI CreateCompatibleDC(HDC source);
extern BOOL WINAPI DeleteDC(HDC dc);
extern HBITMAP WINAPI CreateDIBSection(HDC dc, const BITMAPINFO *info, UINT usage, void **bits, HANDLE section, DWORD offset);
extern HGDIOBJ WINAPI SelectObject(HDC dc, HGDIOBJ object);
extern BOOL WINAPI DeleteObject(HGDIOBJ object);
extern LSTATUS WINAPI RegGetValueW(HKEY key, const WCHAR *subkey, const WCHAR *value, DWORD flags, DWORD *type, void *data, DWORD *size);
extern LSTATUS WINAPI RegSetKeyValueW(HKEY key, const WCHAR *subkey, const WCHAR *value, DWORD type, const void *data, DWORD size);

#endif
#endif
