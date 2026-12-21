#pragma once
// Dark-glass GDI+ UI widgets for ProbablyStolenMod (MortuusMod v3.5 visual baseline).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include "config.h"

namespace sk_mod {

using namespace Gdiplus;

// ---- Shared GDI+ / Surface State ----
inline ULONG_PTR g_gdiplus = 0;
inline HDC       g_mdc = nullptr;
inline HBITMAP   g_dib = nullptr;
inline void*     g_bits = nullptr;
inline int       g_bw = 0, g_bh = 0;

inline FontFamily* g_ff     = nullptr;
inline Font*       g_fontB  = nullptr; // 23.5px Bold
inline Font*       g_font   = nullptr; // 16.0px Bold
inline Font*       g_fontSB = nullptr; // 15.0px Bold
inline Font*       g_fontS  = nullptr; // 14.0px Bold
inline Font*       g_fontXS = nullptr; // 12.5px Bold

// ---- Input / Menu State ----
inline int   g_mx = 0, g_my = 0;
inline bool  g_mdown = false, g_mprev = false;
inline bool  g_clickLatch = false;
inline int   g_clickX = 0, g_clickY = 0;
inline int   g_dragRow = -1;
inline std::atomic<int> g_wheelAccum{0};
inline int   g_frameWheel = 0;

inline bool  g_menuOpen = true;
inline float g_menuX = -1.f, g_menuY = -1.f;
inline float g_menuW = 1040.f, g_menuH = 780.f;
inline constexpr int kShadowPad = 12;

// Atomic panel & header geometry in game-client coordinates for hardware-speed WndProc drag & blocking
inline std::atomic<int>  g_panelL{0}, g_panelT{0}, g_panelR{0}, g_panelB{0};
inline std::atomic<int>  g_langL{0},  g_langT{0},  g_langR{0},  g_langB{0};
inline std::atomic<bool> g_draggingAtom{false};
inline std::atomic<int>  g_dragOffXAtom{0}, g_dragOffYAtom{0};
inline std::atomic<int>  g_menuXAtom{-1}, g_menuYAtom{-1};
inline std::atomic<int>  g_menuWAtom{1040}, g_menuHAtom{780};

inline int   g_mainCat = 0;
inline int   g_catSub[6]{};
inline int   g_tab = 0;

// Hotkey binding target (nullptr = idle)
inline int*  g_bindKeyPtr = nullptr;

// Numeric direct edit
inline float*      g_editFloatPtr = nullptr;
inline float       g_editLo = 0.f, g_editHi = 9999999.f;
inline std::string g_editBuf;

// Text edit (search / rename)
inline std::wstring* g_editTextPtr = nullptr;
inline size_t        g_editTextMax = 64;

inline std::wstring g_searchBuf;
inline std::wstring g_globalSearchBuf;
inline int          g_globalSearchScroll = 0;
inline int          g_globalSearchSel = 0;
inline bool         g_globalSearchEnter = false;
inline std::atomic<bool> g_focusGlobalSearch{false};
inline std::wstring g_highlightTitle;
inline ULONGLONG    g_highlightUntil = 0;
inline std::wstring g_renameStoreBuf;
inline std::wstring g_renamePlayerBuf;
inline std::wstring g_renameItemBuf;
inline int          g_spawnScroll = 0;
inline int          g_spawnSelIdx = -1;
inline int          g_netScroll = 0;
inline int          g_endingConfirm = 0; // 0=idle, 1=buyout armed, 2=arrest armed

inline const wchar_t* g_tooltipText = nullptr;
inline float          g_tooltipX = 0.f, g_tooltipY = 0.f;

inline std::wstring g_toastMsg;
inline ULONGLONG    g_toastUntil = 0;

inline void ShowToast(const wchar_t* msg, DWORD ms = 2500) {
    g_toastMsg = msg ? msg : L"";
    g_toastUntil = GetTickCount64() + ms;
}
inline void ShowToastStr(const std::wstring& msg, DWORD ms = 2500) {
    g_toastMsg = msg;
    g_toastUntil = GetTickCount64() + ms;
}

// ---- Standard Dark-Glass Palette (MortuusMod v3.5) ----
inline Color Accent(int a = 255)  { return Color(a, 0x8B, 0x6C, 0xFF); }
inline Color Panel(int a = 248)   { return Color(a, 0x12, 0x14, 0x1D); }
inline Color SideBg(int a = 255)  { return Color(a, 0x0C, 0x0D, 0x14); }
inline Color SubBarBg(int a = 255){ return Color(a, 0x10, 0x12, 0x1B); }
inline Color CardBg(int a = 255)  { return Color(a, 0x18, 0x1B, 0x26); }
inline Color TextC(int a = 255)   { return Color(a, 255, 255, 255); }
inline Color DimC(int a = 255)    { return Color(a, 0xE2, 0xE4, 0xF4); }
inline Color ValueC(int a = 255)  { return Color(a, 0x76, 0xEB, 0xFF); }
inline Color SecC(int a = 255)    { return Color(a, 0xC6, 0xB2, 0xFF); }
inline Color WarnC(int a = 255)   { return Color(a, 0xFF, 0xB8, 0x5C); }
inline Color GoodC(int a = 255)   { return Color(a, 0x68, 0xF0, 0xA8); }
inline Color BadC(int a = 255)    { return Color(a, 0xFF, 0x6E, 0x7A); }

inline void DestroySurface() {
    if (g_mdc && g_dib) { SelectObject(g_mdc, GetStockObject(NULL_BRUSH)); DeleteObject(g_dib); }
    if (g_mdc) DeleteDC(g_mdc);
    g_mdc = nullptr; g_dib = nullptr; g_bits = nullptr; g_bw = g_bh = 0;
}

inline bool EnsureSurface(int w, int h) {
    if (w <= 0 || h <= 0) return false;
    if (g_mdc && g_bw == w && g_bh == h) return true;
    DestroySurface();
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_mdc = CreateCompatibleDC(nullptr);
    g_dib = CreateDIBSection(g_mdc, &bi, DIB_RGB_COLORS, &g_bits, nullptr, 0);
    if (!g_dib) { DestroySurface(); return false; }
    SelectObject(g_mdc, g_dib);
    g_bw = w; g_bh = h;
    return true;
}

// 64-bit vectorized alpha normalization for GDI+ 32bpp DIB -> UpdateLayeredWindow (2 px/iter)
inline void NormalizeDibAlpha(void* bits, int w, int h) {
    if (!bits || w <= 0 || h <= 0) return;
    size_t total = (size_t)w * (size_t)h;
    uint64_t* q = reinterpret_cast<uint64_t*>(bits);
    size_t pairs = total >> 1;
    for (size_t i = 0; i < pairs; ++i) {
        uint64_t v = q[i];
        uint32_t lo = (uint32_t)(v & 0xFFFFFFFFu);
        uint32_t hi = (uint32_t)(v >> 32);
        if ((lo & 0x00FFFFFFu) != 0 && (lo & 0xFF000000u) == 0) lo |= 0xFF000000u;
        if ((hi & 0x00FFFFFFu) != 0 && (hi & 0xFF000000u) == 0) hi |= 0xFF000000u;
        q[i] = ((uint64_t)hi << 32) | lo;
    }
    if (total & 1) {
        uint32_t* p = reinterpret_cast<uint32_t*>(bits);
        uint32_t v = p[total - 1];
        if ((v & 0x00FFFFFFu) != 0 && (v & 0xFF000000u) == 0) p[total - 1] = v | 0xFF000000u;
    }
}

inline void InitFonts() {
    if (g_ff) return;
    g_ff = new FontFamily(L"Microsoft YaHei");
    if (!g_ff->IsAvailable()) { delete g_ff; g_ff = new FontFamily(L"Segoe UI"); }
    g_fontB  = new Font(g_ff, 22.5f, FontStyleBold, UnitPixel);
    g_font   = new Font(g_ff, 15.5f, FontStyleBold, UnitPixel);
    g_fontSB = new Font(g_ff, 14.5f, FontStyleBold, UnitPixel);
    g_fontS  = new Font(g_ff, 13.5f, FontStyleBold, UnitPixel);
    g_fontXS = new Font(g_ff, 12.0f, FontStyleBold, UnitPixel);
}

inline void ShutdownGdi() {
    DestroySurface();
    delete g_fontB;  g_fontB = nullptr;
    delete g_font;   g_font = nullptr;
    delete g_fontSB; g_fontSB = nullptr;
    delete g_fontS;  g_fontS = nullptr;
    delete g_fontXS; g_fontXS = nullptr;
    delete g_ff;     g_ff = nullptr;
}

// ---- Drawing Primitives ----
inline void FillRound(Graphics& g, RectF r, float rad, Color c) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { SolidBrush b(c); g.FillRectangle(&b, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    SolidBrush b(c);
    g.FillPath(&b, &p);
}

inline void StrokeRound(Graphics& g, RectF r, float rad, Color c, float w = 1.f) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { Pen pen(c, w); g.DrawRectangle(&pen, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    Pen pen(c, w);
    g.DrawPath(&pen, &p);
}

inline void Text(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f, bool center = false, bool right = false) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetAlignment(center ? StringAlignmentCenter : (right ? StringAlignmentFar : StringAlignmentNear));
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline void TextWrap(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentNear);
    sf.SetAlignment(StringAlignmentNear);
    sf.SetTrimming(StringTrimmingEllipsisWord);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline bool MouseIn(float x, float y, float w, float h) {
    return g_mx >= x && g_mx <= x + w && g_my >= y && g_my <= y + h;
}
inline bool Clicked(float x, float y, float w, float h) {
    if (g_clickLatch && g_clickX >= x && g_clickX <= x + w && g_clickY >= y && g_clickY <= y + h) {
        g_clickLatch = false;
        return true;
    }
    return false;
}

inline int g_rowCounter = 0;
inline void ResetWidgets() {
    g_rowCounter = 0;
    g_tooltipText = nullptr;
}

inline void ApplyLiveNumericBuf() {
    if (!g_editFloatPtr || g_editBuf.empty()) return;
    char* endp = nullptr;
    float nv = strtof(g_editBuf.c_str(), &endp);
    if (endp != g_editBuf.c_str() && std::isfinite(nv)) {
        if (nv < g_editLo) nv = g_editLo;
        if (nv > g_editHi) nv = g_editHi;
        *g_editFloatPtr = nv;
    }
}
inline void CommitNumericEdit() {
    ApplyLiveNumericBuf();
    g_editFloatPtr = nullptr;
    g_editBuf.clear();
}
inline void CancelAllEdits() {
    CommitNumericEdit();
    g_editTextPtr = nullptr;
    g_bindKeyPtr = nullptr;
}

inline std::wstring VkDisplayName(int vk) {
    if (vk <= 0) return T(L"未绑定", L"未綁定", L"None");
    switch (vk) {
        case VK_SPACE: return L"SPACE";
        case VK_TAB: return L"TAB";
        case VK_CAPITAL: return L"CAPS";
        case VK_OEM_3: return L"~";
        case VK_OEM_MINUS: return L"-";
        case VK_OEM_PLUS: return L"=";
        case VK_HOME: return L"HOME";
        case VK_PRIOR: return L"PGUP";
        case VK_NEXT: return L"PGDN";
        default: break;
    }
    if (vk >= '0' && vk <= '9') return std::wstring(1, (wchar_t)vk);
    if (vk >= 'A' && vk <= 'Z') return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_F1 && vk <= VK_F12) { wchar_t b[8]; swprintf(b, 8, L"F%d", vk - VK_F1 + 1); return b; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { wchar_t b[12]; swprintf(b, 12, L"NUM%d", vk - VK_NUMPAD0); return b; }
    wchar_t b[16]; swprintf(b, 16, L"VK_%d", vk); return b;
}

inline void SectionTitle(Graphics& g, float x, float y, float w, const wchar_t* title) {
    Text(g, title, RectF(x + 2.f, y, w - 4.f, 22.f), SecC(), g_fontSB);
    FillRound(g, RectF(x, y + 22.f, w, 1.f), 0.5f, Color(55, 198, 178, 255));
}

inline void Card(Graphics& g, float x, float y, float w, float h, const wchar_t* title = nullptr) {
    FillRound(g, RectF(x, y, w, h), 10.f, CardBg(245));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 10.f, Color(65, 160, 148, 255), 1.f);
    if (title && *title) {
        Text(g, title, RectF(x + 12.f, y + 5.f, w - 24.f, 22.f), SecC(), g_fontSB);
        FillRound(g, RectF(x + 10.f, y + 28.f, w - 20.f, 1.f), 0.5f, Color(55, 198, 178, 255));
    }
}

inline void HelpBadge(Graphics& g, float x, float y, const wchar_t* tip) {
    bool hov = MouseIn(x, y, 20.f, 20.f);
    FillRound(g, RectF(x, y, 20.f, 20.f), 10.f, hov ? Accent(230) : Color(120, 74, 78, 110));
    Text(g, L"?", RectF(x, y, 20.f, 20.f), TextC(), g_fontXS, true);
    if (hov && tip && *tip) {
        g_tooltipText = tip;
        g_tooltipX = x + 26.f;
        g_tooltipY = y;
    }
}

inline bool Toggle(Graphics& g, float x, float y, float w, const wchar_t* label, bool* v,
                   float h = 34.f, const wchar_t* tip = nullptr) {
    g_rowCounter++;
    bool hov = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8.f, hov ? Color(255, 42, 46, 66) : Color(255, 29, 32, 46));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 8.f,
                hov ? Color(140, 180, 158, 255) : Color(65, 255, 255, 255), 1.f);
    float rightPad = tip ? 88.f : 64.f;
    Text(g, label, RectF(x + 11.f, y, w - rightPad, h), TextC(), g_fontS);
    if (tip && *tip) HelpBadge(g, x + w - 82.f, y + (h - 20.f) * 0.5f, tip);
    float sx = x + w - 56.f, sy = y + (h - 20.f) * 0.5f;
    FillRound(g, RectF(sx, sy, 44.f, 20.f), 10.f, *v ? Accent(255) : Color(255, 70, 74, 96));
    if (!*v) StrokeRound(g, RectF(sx, sy, 44.f, 20.f), 10.f, Color(120, 190, 194, 220), 1.f);
    float knob = *v ? sx + 26.f : sx + 3.f;
    SolidBrush kb(Color(255, 255, 255, 255));
    g.FillEllipse(&kb, (REAL)knob, (REAL)(sy + 2.5f), (REAL)15.f, (REAL)15.f);
    if (Clicked(x, y, tip ? (w - 84.f) : w, h)) {
        *v = !*v;
        return true;
    }
    return false;
}

inline bool Button(Graphics& g, float x, float y, float w, const wchar_t* label, float h = 32.f,
                   bool accent = false, bool danger = false, bool disabled = false) {
    g_rowCounter++;
    bool hov = !disabled && MouseIn(x, y, w, h);
    Color bg = disabled ? Color(255, 36, 38, 44)
             : danger   ? (hov ? Color(255, 210, 68, 84) : Color(255, 162, 50, 66))
             : accent   ? (hov ? Color(255, 158, 128, 255) : Accent(235))
                        : (hov ? Color(255, 56, 60, 88) : Color(255, 38, 42, 60));
    Color fg = disabled ? Color(255, 132, 136, 148) : TextC();
    Color br = disabled ? Color(55, 110, 115, 130)
             : danger   ? Color(160, 255, 120, 130)
             : accent   ? Color(200, 200, 185, 255)
                        : (hov ? Color(145, 180, 160, 255) : Color(80, 255, 255, 255));
    FillRound(g, RectF(x, y, w, h), 7.f, bg);
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 7.f, br, 1.f);
    Text(g, label, RectF(x + 6.f, y, w - 12.f, h), fg, g_fontS, true);
    if (!disabled && Clicked(x, y, w, h)) return true;
    return false;
}

inline bool SelectButton(Graphics& g, float x, float y, float w, const wchar_t* label, bool selected, float h = 28.f) {
    g_rowCounter++;
    bool hov = MouseIn(x, y, w, h);
    Color bg = selected ? Color(255, 76, 62, 136) : (hov ? Color(255, 42, 46, 68) : Color(255, 26, 29, 42));
    Color br = selected ? ValueC(220) : Color(50, 200, 205, 230);
    FillRound(g, RectF(x, y, w, h), 6.f, bg);
    if (selected || hov) StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 6.f, br, 1.f);
    Text(g, label, RectF(x + 8.f, y, w - 16.f, h), selected ? TextC() : DimC(), g_fontXS);
    return Clicked(x, y, w, h);
}

inline void Slider(Graphics& g, float x, float y, float w, const wchar_t* label, float* v,
                   float lo, float hi, const wchar_t* fmt, float h = 42.f) {
    int row = ++g_rowCounter;
    bool hov = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8.f, hov ? Color(255, 38, 42, 60) : Color(255, 29, 32, 46));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 8.f,
                hov ? Color(140, 180, 158, 255) : Color(65, 255, 255, 255), 1.f);
    Text(g, label, RectF(x + 10.f, y + 2.f, w - 106.f, 20.f), TextC(), g_fontS);
    wchar_t val[64];
    swprintf(val, 64, fmt, *v);
    Text(g, val, RectF(x, y + 2.f, w - 10.f, 20.f), ValueC(), g_fontS, false, true);
    float ty = y + h - 13.f;
    FillRound(g, RectF(x + 10.f, ty, w - 20.f, 6.f), 3.f, Color(255, 68, 72, 96));
    float t = (hi > lo) ? ((*v - lo) / (hi - lo)) : 0.f;
    t = std::max(0.f, std::min(1.f, t));
    if (t > 0.01f) FillRound(g, RectF(x + 10.f, ty, (w - 20.f) * t, 6.f), 3.f, Accent(255));
    SolidBrush kb(Color(255, 255, 255, 255));
    g.FillEllipse(&kb, (REAL)(x + 10.f + (w - 20.f) * t - 5.5f), (REAL)(ty - 2.5f), (REAL)11.f, (REAL)11.f);
    if (Clicked(x, y, w, h) || (MouseIn(x, y, w, h) && g_mdown && g_dragRow == -1)) g_dragRow = row;
    if (g_dragRow == row && g_mdown) {
        float nt = std::max(0.f, std::min(1.f, (g_mx - (x + 10.f)) / (w - 20.f)));
        *v = lo + nt * (hi - lo);
    }
}

inline void SliderReset(Graphics& g, float x, float y, float w, const wchar_t* label, float* v,
                        float lo, float hi, const wchar_t* fmt, float resetVal = 1.f, float h = 42.f) {
    const float bw = 52.f;
    Slider(g, x, y, w - bw - 5.f, label, v, lo, hi, fmt, h);
    if (Button(g, x + w - bw, y + 5.f, bw, T(L"重置", L"重設", L"RST"), h - 10.f)) {
        *v = resetVal;
    }
}

inline void NumericInputReset(Graphics& g, float x, float y, float w, const wchar_t* label,
                              float* v, float lo, float hi, float resetVal, bool isInt = true, float h = 34.f) {
    const float bw = 48.f, iw = 104.f;
    bool editing = (g_editFloatPtr == v);
    FillRound(g, RectF(x, y, w - bw - 5.f, h), 7.f, Color(255, 28, 31, 44));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - bw - 6.f, h - 1.f), 7.f,
                editing ? ValueC(235) : Color(65, 255, 255, 255), editing ? 1.5f : 1.f);
    Text(g, label, RectF(x + 10.f, y, w - bw - iw - 24.f, h), TextC(), g_fontS);

    float ix = x + w - bw - iw - 10.f;
    FillRound(g, RectF(ix, y + 4.f, iw, h - 8.f), 5.f, editing ? Color(255, 18, 22, 34) : Color(255, 20, 23, 32));
    StrokeRound(g, RectF(ix + 0.5f, y + 4.5f, iw - 1.f, h - 9.f), 5.f,
                editing ? ValueC(255) : Color(90, 140, 150, 195), 1.f);
    wchar_t val[48];
    if (editing) {
        std::wstring wb(g_editBuf.begin(), g_editBuf.end());
        swprintf(val, 48, L"%ls|", wb.c_str());
    } else if (isInt) {
        swprintf(val, 48, L"%.0f", *v);
    } else {
        swprintf(val, 48, L"%.2f", *v);
    }
    Text(g, val, RectF(ix + 4.f, y + 4.f, iw - 8.f, h - 8.f), ValueC(), g_fontS, true);
    if (Clicked(ix, y + 2.f, iw, h - 4.f)) {
        CommitNumericEdit();
        g_editTextPtr = nullptr;
        g_bindKeyPtr = nullptr;
        g_editFloatPtr = v;
        g_editLo = lo;
        g_editHi = hi;
        g_editBuf.clear();
    }
    if (Button(g, x + w - bw, y + 2.f, bw, T(L"重置", L"重設", L"RST"), h - 4.f)) {
        if (g_editFloatPtr == v) CancelAllEdits();
        *v = resetVal;
    }
}

inline void TextInputBox(Graphics& g, float x, float y, float w, const wchar_t* placeholder,
                         std::wstring* buf, size_t maxLen = 48, float h = 32.f) {
    bool editing = (g_editTextPtr == buf);
    FillRound(g, RectF(x, y, w, h), 7.f, editing ? Color(255, 18, 22, 34) : Color(255, 24, 27, 38));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 7.f,
                editing ? ValueC(245) : Color(85, 145, 150, 200), editing ? 1.5f : 1.f);
    std::wstring shown = buf ? *buf : L"";
    Color tc = TextC();
    if (editing) shown += L"|";
    else if (shown.empty()) { shown = placeholder ? placeholder : L""; tc = Color(255, 130, 136, 160); }
    Text(g, shown.c_str(), RectF(x + 10.f, y, w - 20.f, h), tc, g_fontS);
    if (Clicked(x, y, w, h)) {
        CommitNumericEdit();
        g_bindKeyPtr = nullptr;
        g_editTextPtr = buf;
        g_editTextMax = maxLen;
    }
}

inline void HotkeyRow(Graphics& g, float x, float y, float w, const wchar_t* label, int* keyPtr, float h = 36.f) {
    bool binding = (g_bindKeyPtr == keyPtr);
    FillRound(g, RectF(x, y, w, h), 8.f, Color(255, 29, 32, 46));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 8.f,
                binding ? ValueC(240) : Color(65, 255, 255, 255), binding ? 1.5f : 1.f);
    Text(g, label, RectF(x + 12.f, y, w - 160.f, h), TextC(), g_fontS);
    std::wstring kt = binding ? T(L"请按键...", L"請按鍵...", L"Press key...") : VkDisplayName(*keyPtr);
    float bx = x + w - 142.f;
    if (Button(g, bx, y + 4.f, 92.f, kt.c_str(), h - 8.f, binding)) {
        CommitNumericEdit();
        g_editTextPtr = nullptr;
        g_bindKeyPtr = binding ? nullptr : keyPtr;
    }
    if (Button(g, x + w - 46.f, y + 4.f, 38.f, L"X", h - 8.f)) {
        if (binding) g_bindKeyPtr = nullptr;
        *keyPtr = 0;
    }
}

inline void KvLine(Graphics& g, float x, float y, float w, const wchar_t* k, const wchar_t* v, Color vc = ValueC()) {
    Text(g, k, RectF(x, y, w * 0.46f, 20.f), DimC(), g_fontXS);
    Text(g, v, RectF(x + w * 0.44f, y, w * 0.56f, 20.f), vc, g_fontXS, false, true);
}

inline void DrawTooltipAndToast(Graphics& g, float panelX, float panelY, float panelW, float panelH) {
    if (g_tooltipText && *g_tooltipText) {
        float tw = 280.f, th = 68.f;
        float tx = g_tooltipX, ty = g_tooltipY;
        if (tx + tw > panelX + panelW - 10.f) tx = panelX + panelW - tw - 10.f;
        if (ty + th > panelY + panelH - 10.f) ty = panelY + panelH - th - 10.f;
        FillRound(g, RectF(tx, ty, tw, th), 8.f, Color(250, 20, 23, 34));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, th - 1.f), 8.f, Accent(200), 1.2f);
        TextWrap(g, g_tooltipText, RectF(tx + 10.f, ty + 8.f, tw - 20.f, th - 16.f), TextC(), g_fontXS);
    }
    if (!g_toastMsg.empty() && GetTickCount64() < g_toastUntil) {
        float tw = 420.f, th = 36.f;
        float tx = panelX + (panelW - tw) * 0.5f;
        float ty = panelY + panelH - 48.f;
        FillRound(g, RectF(tx, ty, tw, th), 9.f, Color(245, 22, 26, 40));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, th - 1.f), 9.f, ValueC(210), 1.4f);
        Text(g, g_toastMsg.c_str(), RectF(tx + 12.f, ty, tw - 24.f, th), ValueC(), g_fontS, true);
    }
}

} // namespace sk_mod
