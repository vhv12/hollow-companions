#include "input.hpp"
#include "desktop.h"
#include "centers.hpp"
#include <ole2.h>
#include <uiautomationclient.h>
#include <algorithm>
#include <cwchar>

namespace keyboard {
namespace {
struct Focus {
    HWND top{}, control{};
    HKL layout{};
    bool operator==(const Focus &b) const {
        return top == b.top && control == b.control && layout == b.layout;
    }
};
Focus currentFocus() {
    Focus f;
    f.top = GetForegroundWindow();
    DWORD thread = f.top ? GetWindowThreadProcessId(f.top, nullptr) : 0;
    if (!thread) return {};
    GUITHREADINFO info{sizeof(info), 0, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, {}};
    if (GetGUIThreadInfo(thread, &info)) f.control = info.hwndFocus;
    DWORD focusThread = f.control ? GetWindowThreadProcessId(f.control, nullptr) : 0;
    f.layout = GetKeyboardLayout(focusThread ? focusThread : thread);
    return f;
}

struct Press { Tap tap; uint64_t order = 0; };
struct KeyboardState {
    Focus focus;
    Keys keys;
    Press held[512]{};
    unsigned selected[2]{};
    uint64_t sequence = 0;
};
KeyboardState state;
SRWLOCK lock = SRWLOCK_INIT;
struct Guard {
    Guard() { AcquireSRWLockExclusive(&lock); }
    ~Guard() { ReleaseSRWLockExclusive(&lock); }
};
bool enabled = false;
int previewLayout = 0;
unsigned generation = 0, resetNumber = 0;
HWND receiver = nullptr;
HANDLE threadHandle = nullptr, ready = nullptr;
HINSTANCE module = nullptr;
// These objects and modifier states belong exclusively to the input thread.
IUIAutomation *automation = nullptr;
IUIAutomationCacheRequest *properties = nullptr;
BYTE modifiers[256]{};
unsigned modifierReset = static_cast<unsigned>(-1);

bool arabicLetter(wchar_t ch) { return ch >= 0x0600 && ch <= 0x06ff; }

bool nativeArabic(HKL layout) {
    if (!layout) return false;
    // The input language and the physical layout can be set independently.
    // Ask about the unmodified home-row key without changing the compose state.
    BYTE plain[256]{};
    wchar_t sample[8]{};
    UINT key = MapVirtualKeyExW(0x1e, MAPVK_VSC_TO_VK_EX, layout);
    if (key && ToUnicodeEx(key, 0x1e, plain, sample, 8, 4, layout) > 0)
        return arabicLetter(sample[0]);
    return PRIMARYLANGID(LOWORD(reinterpret_cast<ULONG_PTR>(layout))) == LANG_ARABIC;
}

void clearLocked() {
    uint64_t lastActivity = state.keys.activity;
    state = {};
    state.keys.activity = lastActivity;
    ++generation;
}
void syncLocked(Focus f) {
    if (!(state.focus == f)) {
        clearLocked();
        state.focus = f;
        state.keys.arabic = previewLayout ? previewLayout == GHOST_ARABIC : nativeArabic(f.layout);
    }
}
int cellFor(unsigned scan, bool extended) {
    if (extended) return scan == 0x1c ? 41 : -1;
    if (scan >= 2 && scan <= 13) return static_cast<int>(scan) - 1;
    if (scan >= 16 && scan <= 27) return 15 + static_cast<int>(scan) - 16;
    if (scan >= 30 && scan <= 40) return 29 + static_cast<int>(scan) - 30;
    if (scan >= 44 && scan <= 53) return 43 + static_cast<int>(scan) - 44;
    switch (scan) {
        case 41: return 0;
        case 14: return 13;
        case 15: return 14;
        case 43: return 27;
        case 58: return 28;
        case 28: return 41;
        case 42: return 42;
        case 54: return 54;
        case 57: return 56;
        default: return -1;
    }
}
int handFor(int cell) { return keyCenters[cell].x >= 145; }

bool acceptsKeys(Focus f) {
    if (!f.top || !f.layout) return false;
    DWORD process = 0;
    GetWindowThreadProcessId(f.top, &process);
    if (process == GetCurrentProcessId()) return false;
    wchar_t name[96]{};
    if (f.control) GetClassNameW(f.control, name, 96);
    // Classic Edit and RichEdit expose protection directly, including a custom mask.
    if (!_wcsicmp(name, L"Edit") || !_wcsnicmp(name, L"RichEdit", 8)) {
        if (GetWindowLongPtrW(f.control, GWL_STYLE) & ES_PASSWORD) return false;
        DWORD_PTR mask = 0;
        return SendMessageTimeoutW(f.control, EM_GETPASSWORDCHAR, 0, 0,
                                   SMTO_ABORTIFHUNG | SMTO_BLOCK, 70, &mask) && !mask;
    }
    if (!properties) return false;
    IUIAutomationElement *element = nullptr;
    if (FAILED(automation->GetFocusedElementBuildCache(properties, &element)) || !element) return false;
    VARIANT password;
    VariantInit(&password);
    HRESULT result = element->GetCachedPropertyValueEx(UIA_IsPasswordPropertyId, TRUE, &password);
    bool allowed = SUCCEEDED(result) && password.vt == VT_BOOL && password.boolVal == VARIANT_FALSE;
    VariantClear(&password);
    element->Release();
    return allowed;
}

void updateModifiers(UINT key, bool down) {
    switch (key) {
        case VK_CAPITAL:
            if (down && !(modifiers[key] & 0x80)) modifiers[key] ^= 1;
            modifiers[key] = (modifiers[key] & 1) | (down ? 0x80 : 0);
            break;
        case VK_LSHIFT: case VK_RSHIFT: case VK_LCONTROL: case VK_RCONTROL:
        case VK_LMENU: case VK_RMENU: case VK_LWIN: case VK_RWIN:
            modifiers[key] = down ? 0x80 : 0;
            break;
        default: return;
    }
    modifiers[VK_SHIFT] = modifiers[VK_LSHIFT] | modifiers[VK_RSHIFT];
    modifiers[VK_CONTROL] = modifiers[VK_LCONTROL] | modifiers[VK_RCONTROL];
    modifiers[VK_MENU] = modifiers[VK_LMENU] | modifiers[VK_RMENU];
}
// Only the two explicitly selected preview layouts use a fixed mapping.
// Rows have the same physical cells as the artwork. A space marks a control.
Glyph fixedGlyph(int cell, bool arabic) {
    static constexpr const wchar_t *us[] = {
        L"`1234567890-= ", L" qwertyuiop[]\\", L" asdfghjkl;'  ", L" zxcvbnm,./   "};
    static constexpr const wchar_t *usShift[] = {
        L"~!@#$%^&*()_+ ", L" QWERTYUIOP{}|", L" ASDFGHJKL:\"  ", L" ZXCVBNM<>?   "};
    static constexpr const wchar_t *ar[] = {
        L"ذ1234567890-= ", L" ضصثقفغعهخحجد\\", L" شسيبلاتنمكط  ", L" ئءؤر ىةوزظ   "};
    static constexpr const wchar_t *arShift[] = {
        L"ّ!@#$%^&*)(_+ ", L" ًٌَُ إ‘÷×؛<>|", L" ٍِ][ أـ،/:\"  ", L" ~ْ}{ آ’,.؟   "};
    Glyph glyph{};
    if (cell < 0 || cell >= 56 || modifiers[VK_CONTROL] || modifiers[VK_MENU]) return glyph;
    int row = cell / 14, col = cell % 14;
    bool shift = modifiers[VK_SHIFT] != 0;
    if (arabic && ((cell == 19 && shift) || (cell == 33 && shift) || cell == 47)) {
        glyph[0] = L'ل';
        glyph[1] = cell == 19 ? L'إ' : cell == 33 ? L'أ' : shift ? L'آ' : L'ا';
        return glyph;
    }
    wchar_t base = (arabic ? ar : us)[row][col];
    if (!arabic && base >= L'a' && base <= L'z' && (modifiers[VK_CAPITAL] & 1)) shift = !shift;
    wchar_t c = (arabic ? (shift ? arShift : ar) : (shift ? usShift : us))[row][col];
    if (c > L' ') glyph[0] = c;
    return glyph;
}

Glyph translate(UINT vk, UINT scan, HKL layout, int cell) {
    Glyph text{};
    if (modifiers[VK_LWIN] || modifiers[VK_RWIN] ||
        ((modifiers[VK_CONTROL] || modifiers[VK_MENU]) && !modifiers[VK_RMENU])) return text;
    if (previewLayout) return fixedGlyph(cell, previewLayout == GHOST_ARABIC);
    BYTE keys[256];
    std::copy_n(modifiers, 256, keys);
    keys[vk] |= 0x80;
    // Flag 4 leaves the application's dead-key and compose state untouched.
    int count = ToUnicodeEx(vk, scan, keys, text.data(), static_cast<int>(text.size()) - 1, 4, layout);
    if (count <= 0 || count >= static_cast<int>(text.size())) return {};
    for (int i = 0; i < count; ++i)
        if (text[i] <= L' ' || (text[i] >= 0x7f && text[i] <= 0x9f)) return {};
    text[count] = 0;
    return text;
}

void release(unsigned id, int hand, uint64_t now) {
    if (!state.held[id].order) return;
    state.keys.activity = now;
    state.held[id] = {};
    if (state.selected[hand] != id) return;
    Tap &tap = state.keys.hands[hand];
    tap.held = false;
    tap.until = std::max(tap.until, now + 48);
    uint64_t newest = 0;
    for (unsigned i = 0; i < 512; ++i) {
        const Press &p = state.held[i];
        if (p.order > newest && handFor(p.tap.cell) == hand) {
            newest = p.order;
            state.selected[hand] = i;
            tap = p.tap;
            state.keys.lastCell = tap.cell;
        }
    }
}

void seedModifiers() {
    if (modifierReset == resetNumber) return;
    std::fill_n(modifiers, 256, 0);
    const UINT watched[] = {VK_LSHIFT, VK_RSHIFT, VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU, VK_LWIN, VK_RWIN};
    for (UINT v : watched) updateModifiers(v, GetAsyncKeyState(v) < 0);
    modifiers[VK_CAPITAL] = GetKeyState(VK_CAPITAL) & 1;
    modifierReset = resetNumber;
}

void receive(const RAWKEYBOARD &key) {
    if (key.MakeCode == 0xff || key.VKey == 0xff || (key.Flags & RI_KEY_E1)) return;
    Focus f = currentFocus();
    unsigned stamp;
    {
        Guard guard;
        if (!enabled) return;
        syncLocked(f);
        stamp = generation;
        seedModifiers();
    }
    bool extended = (key.Flags & RI_KEY_E0) != 0;
    UINT scan = key.MakeCode ? key.MakeCode : MapVirtualKeyExW(key.VKey, MAPVK_VK_TO_VSC_EX, f.layout) & 255;
    if (scan >= 256) return;
    UINT vk = MapVirtualKeyExW(scan | (extended ? 0xe000 : 0), MAPVK_VSC_TO_VK_EX, f.layout);
    if (!vk || vk > 255) vk = key.VKey;
    if (vk > 255) return;
    bool down = !(key.Flags & RI_KEY_BREAK);
    updateModifiers(vk, down);
    int cell = cellFor(scan, extended);
    if (cell < 0) {
        Guard guard;
        if (enabled && down && generation == stamp) state.keys.activity = GetTickCount64();
        return;
    }
    unsigned id = scan + (extended ? 256 : 0);
    int hand = handFor(cell);
    uint64_t now = GetTickCount64();
    if (!down) {
        Guard guard;
        if (stamp == generation && enabled) release(id, hand, now);
        return;
    }
    bool allowed = acceptsKeys(f);
    Focus after = currentFocus();
    // A slow accessibility provider must never replay old keys in a new field.
    bool fresh = GetTickCount() - static_cast<DWORD>(GetMessageTime()) <= 360;
    Guard guard;
    if (generation != stamp || !enabled) return;
    if (!allowed || !fresh || !(after == f)) {
        clearLocked();
        return;
    }
    state.keys.activity = now;
    if (state.held[id].order) return;
    Tap tap{cell, true, now + 140, translate(vk, scan, f.layout, cell)};
    if (!previewLayout && !modifiers[VK_SHIFT] && ((vk >= 'A' && vk <= 'Z') || (scan >= 0x1e && scan <= 0x26))) {
        wchar_t ch = tap.glyph[0];
        if (arabicLetter(ch)) state.keys.arabic = true;
        else if ((ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z')) state.keys.arabic = false;
    }
    state.held[id] = {tap, ++state.sequence};
    state.selected[hand] = id;
    state.keys.hands[hand] = tap;
    state.keys.lastCell = cell;
    state.keys.pressed = now;
}

LRESULT CALLBACK inputProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_APP + 1) {
        Guard guard;
        if (enabled) seedModifiers();
        return 0;
    }
    if (msg == WM_INPUT) {
        RAWINPUT raw{};
        UINT size = sizeof(raw);
        UINT count = GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
        if (count != UINT(-1) && count >= sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD) && raw.header.dwType == RIM_TYPEKEYBOARD)
            receive(raw.data.keyboard);
    } else if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void CALLBACK focusChanged(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG, DWORD, DWORD) {
    if (hwnd && GetAncestor(hwnd, GA_ROOT) == GetForegroundWindow()) {
        Guard guard;
        clearLocked();
    }
}
DWORD WINAPI inputThread(void *) {
    HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(com)) {
        if (FAILED(CoCreateInstance(CLSID_CUIAutomation8, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&automation))))
            CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&automation));
        if (automation) {
            IUIAutomation2 *timing = nullptr;
            if (SUCCEEDED(automation->QueryInterface(IID_PPV_ARGS(&timing)))) {
                timing->put_ConnectionTimeout(250);
                timing->put_TransactionTimeout(250);
                timing->Release();
            }
            if (SUCCEEDED(automation->CreateCacheRequest(&properties))) {
                properties->AddProperty(UIA_IsPasswordPropertyId);
                properties->put_AutomationElementMode(AutomationElementMode_None);
            }
        }
    }
    WNDCLASSW wc{};
    wc.hInstance = module;
    wc.lpszClassName = L"GhostDesktopInput";
    wc.lpfnWndProc = inputProc;
    if (RegisterClassW(&wc))
        receiver = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, module, nullptr);
    HWINEVENTHOOK focusHook = SetWinEventHook(EVENT_OBJECT_FOCUS, EVENT_OBJECT_FOCUS, nullptr, focusChanged,
                                              0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    SetEvent(ready);
    if (receiver) {
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    }
    if (focusHook) UnhookWinEvent(focusHook);
    if (properties) properties->Release();
    if (automation) automation->Release();
    if (SUCCEEDED(com)) CoUninitialize();
    return 0;
}
}

bool start(HINSTANCE instance) {
    module = instance;
    ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!ready) return false;
    threadHandle = CreateThread(nullptr, 0, inputThread, nullptr, 0, nullptr);
    if (!threadHandle) return false;
    WaitForSingleObject(ready, INFINITE);
    return receiver != nullptr;
}
void stop() {
    enable(false);
    if (receiver) PostMessageW(receiver, WM_CLOSE, 0, 0);
    if (threadHandle) {
        WaitForSingleObject(threadHandle, INFINITE);
        CloseHandle(threadHandle);
    }
    if (ready) CloseHandle(ready);
}
HWND window() { return receiver; }
void enable(bool on) {
    Guard guard;
    enabled = on;
    ++resetNumber;
    clearLocked();
    if (on && receiver) PostMessageW(receiver, WM_APP + 1, 0, 0);
}
Keys snapshot(int layoutMode) {
    Focus f = currentFocus();
    Guard guard;
    if (previewLayout != layoutMode) {
        previewLayout = layoutMode;
        clearLocked();
    }
    syncLocked(f);
    return state.keys;
}
}
