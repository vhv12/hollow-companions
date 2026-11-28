#include "desktop.h"
#include "input.hpp"
#include "art.hpp"
#include "centers.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <iterator>
#include <memory>

using namespace Gdiplus;
namespace {
Motion motion;
Frame previous;
ULONG_PTR gdiplusToken = 0;
IStream *atlasStream = nullptr;
std::unique_ptr<Bitmap> atlas;
std::unique_ptr<FontFamily> family;
constexpr UINT tiltMenu = 40, autoMenu = 41, usMenu = 42, arabicMenu = 43, ghostMenu = 44, hornetMenu = 45;

void tile(Graphics &g, const art::Tile &s, Vec2 offset = {}) {
    RectF dest(s.left + offset.x, s.top + offset.y, s.width / art::scale, s.height / art::scale);
    g.DrawImage(atlas.get(), dest, static_cast<REAL>(s.x), static_cast<REAL>(s.y),
                static_cast<REAL>(s.width), static_cast<REAL>(s.height), UnitPixel);
}

Vec2 between(Vec2 a, Vec2 b, float part) { return {a.x + (b.x-a.x)*part, a.y + (b.y-a.y)*part}; }
void stroke(Graphics &g, GraphicsPath &path, Color color, float width) {
    Pen pen(color, width);
    pen.SetLineJoin(LineJoinRound);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawPath(&pen, &path);
}
void arm(Graphics &g, const Arm &pose) {
    const auto [s,e,p] = pose;
    Vec2 a = between(e,s,.37f), b = between(e,p,.33f);
    GraphicsPath sleeve;
    sleeve.AddLine(s.x,s.y,a.x,a.y);
    sleeve.AddBezier(a.x,a.y,e.x,e.y,e.x,e.y,b.x,b.y);
    sleeve.AddLine(b.x,b.y,p.x,p.y);
    stroke(g,sleeve,Color(255,33,28,38),6.2f);
}

void label(Graphics &g, const Glyph &glyph, Vec2 center, float offset) {
    float left = center.x - 12 + offset, top = center.y - 30;
    GraphicsPath bubble;
    bubble.AddArc(left,top,8.f,8.f,180.f,90.f);
    bubble.AddArc(left+16,top,8.f,8.f,270.f,90.f);
    bubble.AddArc(left+16,top+14,8.f,8.f,0.f,90.f);
    bubble.AddArc(left,top+14,8.f,8.f,90.f,90.f);
    bubble.CloseFigure();
    SolidBrush background(Color(255,37,54,74)), letters(Color(255,237,250,247));
    g.FillPath(&background,&bubble);
    Pen rim(Color(255,155,199,207),1);
    g.DrawPath(&rim,&bubble);
    auto entry = std::lower_bound(std::begin(art::letters), std::end(art::letters), glyph.data(),
        [](const art::Letter &letter, const wchar_t *text) { return std::wcscmp(letter.text, text) < 0; });
    if (entry != std::end(art::letters) && std::wcscmp(entry->text, glyph.data()) == 0) {
        const auto &t = entry->tile;
        tile(g, t, {left + (24 - t.width / art::scale) / 2, top + (22 - t.height / art::scale) / 2});
        return;
    }
    const FontFamily *font = family ? family.get() : FontFamily::GenericSansSerif();
    GraphicsPath ink;
    if (ink.AddString(glyph.data(), -1, font, FontStyleBold, 13.f, PointF(0,0),
                      StringFormat::GenericTypographic()) == Ok) {
        RectF bounds;
        ink.GetBounds(&bounds);
        if (bounds.Width > 0 && bounds.Height > 0) {
            float fit = std::min({1.f, 20.f / bounds.Width, 17.f / bounds.Height});
            GraphicsState saved = g.Save();
            g.TranslateTransform(left + (24 - bounds.Width * fit) / 2, top + (22 - bounds.Height * fit) / 2);
            g.ScaleTransform(fit,fit);
            g.TranslateTransform(-bounds.X,-bounds.Y);
            g.FillPath(&letters,&ink);
            g.Restore(saved);
            return;
        }
    }
    Font fallback(font, 13, FontStyleRegular, UnitPixel);
    StringFormat centered;
    centered.SetAlignment(StringAlignmentCenter);
    centered.SetLineAlignment(StringAlignmentCenter);
    g.DrawString(glyph.data(), -1, &fallback, RectF(left,top,24,22), &centered, &letters);
}

bool paint(uint32_t *pixels, int width, int height, const Frame &f) {
    Bitmap bitmap(width,height,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE *>(pixels));
    Graphics g(&bitmap);
    if (g.GetLastStatus() != Ok || g.Clear(Color(0,0,0,0)) != Ok) return false;
    g.SetPageUnit(UnitPixel);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.ScaleTransform(width / 300.f, height / 254.f);
    static constexpr art::Tile hornetEyes[] = {art::hornet_eyes_open,art::hornet_eyes_left,art::hornet_eyes_right,art::hornet_eyes_sleep};
    static constexpr art::Tile mice[] = {art::mouse_idle,art::mouse_active,art::mouse_left,art::mouse_right,art::mouse_both};
    static constexpr art::Tile eyes[] = {art::eyes_open,art::eyes_left,art::eyes_right,art::eyes_sleep};
    tile(g,f.hornet ? art::hornet_back : art::back,f.body);
    tile(g,f.hornet ? art::hornet_body : art::body,f.body);
    tile(g,f.arabic ? art::desk_ar : art::desk);
    for (int cell : f.lights) if (cell >= 0) tile(g,art::keys[cell]);
    tile(g,mice[f.mousePose],f.mouse);
    for (const Arm &pose : f.arms) arm(g,pose);
    tile(g,f.hornet ? art::hornet_sleeves : art::sleeves,f.body);
    GraphicsState saved = g.Save();
    g.TranslateTransform(139 + f.head.x,145 + f.head.y);
    g.RotateTransform(f.angle);
    g.TranslateTransform(-139,-145);
    tile(g,f.hornet ? art::hornet_head : art::head);
    tile(g,f.hornet ? hornetEyes[f.eyes] : eyes[f.eyes]);
    g.Restore(saved);
    if (f.dream >= 0) tile(g,art::zzz,{f.body.x,f.body.y - 3 * f.dream});
    float spread = 0;
    if (f.labels[0][0] && f.labels[1][0])
        spread = std::max(0.f,26 - (keyCenters[f.lights[1]].x - keyCenters[f.lights[0]].x)) / 2;
    for (int i = 0; i < 2; ++i)
        if (f.labels[i][0]) label(g,f.labels[i],keyCenters[f.lights[i]],i ? spread : -spread);
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus() == Ok;
}
}

int pet_init(HINSTANCE instance) {
    GdiplusStartupInput config;
    if (GdiplusStartup(&gdiplusToken, &config, nullptr) != Ok) return 0;
    HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!resource) return 0;
    const BYTE *png = static_cast<const BYTE *>(LockResource(LoadResource(instance,resource)));
    if (!png) return 0;
    atlasStream = SHCreateMemStream(png, SizeofResource(instance,resource));
    if (!atlasStream) return 0;
    std::unique_ptr<Bitmap> decoded(Bitmap::FromStream(atlasStream));
    if (!decoded || decoded->GetLastStatus() != Ok) return 0;
    atlas.reset(decoded->Clone(0,0,static_cast<int>(decoded->GetWidth()),static_cast<int>(decoded->GetHeight()),
                               PixelFormat32bppPARGB));
    if (!atlas || atlas->GetLastStatus() != Ok) return 0;
    for (const wchar_t *name : {L"Segoe UI", L"Tahoma", L"DejaVu Sans"}) {
        family.reset(new FontFamily(name));
        if (family->GetLastStatus() == Ok && family->IsStyleAvailable(FontStyleBold)) break;
        family.reset();
    }
    motion.started = motion.animated = GetTickCount64();
    return keyboard::start(instance);
}
void pet_finish(void) {
    keyboard::stop();
    family.reset();
    atlas.reset();
    if (atlasStream) atlasStream->Release();
    if (gdiplusToken) GdiplusShutdown(gdiplusToken);
}
HWND pet_keyboard_window(HWND) { return keyboard::window(); }
void pet_reset(int enabled, uint64_t now) {
    keyboard::enable(enabled != 0);
    motion = {};
    motion.started = motion.animated = now;
}
uint64_t pet_motion_time(void) { return motion.movement; }
void pet_look(int dx, int dy, int width, int height) {
    motion.look = {std::clamp(2.f * dx / width,-1.f,1.f), std::clamp(2.f * dy / height,-1.f,1.f)};
}
void pet_mouse(uint64_t now, int dx, int dy, int down, int up, int action) {
    motion.mouseEvent(now, dx, dy, down, up, action != 0);
}
int pet_paint(uint32_t *pixels, int width, int height, int option, int force, uint64_t now) {
    Frame f = motion.sample(now, keyboard::snapshot(option & GHOST_LAYOUT), option & GHOST_TILT);
    f.hornet = (option & HORNET_SELECTED) != 0;
    if (!force && f == previous) return 0;
    if (!paint(pixels,width,height,f)) return -1;
    previous = f;
    return 1;
}
void pet_menu(HMENU menu, int option) {
    HMENU characters = CreatePopupMenu();
    if (characters) {
        AppendMenuW(characters, MF_STRING, ghostMenu, L"Ghost");
        AppendMenuW(characters, MF_STRING, hornetMenu, L"Hornet");
        CheckMenuRadioItem(characters, ghostMenu, hornetMenu, option & HORNET_SELECTED ? hornetMenu : ghostMenu, MF_BYCOMMAND);
        if (!AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(characters), L"Character")) DestroyMenu(characters);
    }
    HMENU layout = CreatePopupMenu();
    if (layout) {
        UINT selected = (option & GHOST_US) ? usMenu : (option & GHOST_ARABIC) ? arabicMenu : autoMenu;
        AppendMenuW(layout, MF_STRING, autoMenu, L"Follow active window");
        AppendMenuW(layout, MF_STRING, usMenu, L"English (US)");
        AppendMenuW(layout, MF_STRING, arabicMenu, L"العربية (101)");
        CheckMenuRadioItem(layout, autoMenu, arabicMenu, selected, MF_BYCOMMAND);
        if (!AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(layout), L"Keyboard preview")) DestroyMenu(layout);
    }
    AppendMenuW(menu, MF_STRING | ((option & GHOST_TILT) ? MF_CHECKED : 0), tiltMenu, L"Tilt head while typing");
}
int pet_menu_choice(UINT selected, int *option) {
    if (selected == ghostMenu) *option &= ~HORNET_SELECTED;
    else if (selected == hornetMenu) *option |= HORNET_SELECTED;
    else if (selected == tiltMenu) *option ^= GHOST_TILT;
    else if (selected >= autoMenu && selected <= arabicMenu) {
        int layout = selected == usMenu ? GHOST_US : selected == arabicMenu ? GHOST_ARABIC : 0;
        *option = (*option & ~GHOST_LAYOUT) | layout;
    } else return 0;
    return 1;
}
