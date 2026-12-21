// ProbablyStolenMod v1.4.2 — Dark-Glass Unity Mono Overlay & Real-Time Trainer
// Architecture:
//   - UnityWndClass WndProc subclass executes ALL Mono calls on Unity's main thread
//   - Hardware-speed zero-redraw header drag via SetWindowPos(SWP_ASYNCWINDOWPOS)
//   - Compact panel-sized DIB surface + 64-bit vectorized alpha normalization
//   - Consumes clicks & wheel strictly inside menu rect when open (never bleeds into shop UI)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <share.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <atomic>
#include <string>
#include "menu_pages.h"

using namespace sk_mod;

static constexpr UINT WM_SK_TICK = WM_APP + 0x53;

static HMODULE g_self = nullptr;
static HWND    g_ov   = nullptr;
static HWND    g_game = nullptr;
static WNDPROC g_origWndProc = nullptr;
static std::atomic<bool> g_running{true};
static int     g_hkPrev[256]{};
static bool    g_numPrev[256]{};

static FILE* g_logFile = nullptr;
static void LogInit() {
    wchar_t dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, dir);
    std::wstring p = std::wstring(dir) + L"shenkong";
    CreateDirectoryW(p.c_str(), nullptr);
    p += L"\\ProbablyStolenMod.log";
    g_logFile = _wfsopen(p.c_str(), L"w", _SH_DENYNO);
}
static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(g_logFile, "[%lu] ", (unsigned long)GetTickCount());
    vfprintf(g_logFile, fmt, ap);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
    va_end(ap);
}

static HWND FindUnityWindow() {
    DWORD selfPid = GetCurrentProcessId();
    struct Ctx { DWORD pid; HWND out; } ctx{ selfPid, nullptr };
    EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp;
        if (!IsWindowVisible(hw)) return TRUE;
        DWORD wp = 0;
        GetWindowThreadProcessId(hw, &wp);
        if (wp != c->pid) return TRUE;
        wchar_t cls[64]{};
        GetClassNameW(hw, cls, 64);
        if (wcscmp(cls, L"UnityWndClass") == 0) {
            c->out = hw;
            return FALSE;
        }
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.out;
}

static bool IsInsideMenuPanel(int clientX, int clientY) {
    if (!g_menuOpenAtom.load(std::memory_order_relaxed)) return false;
    int l = g_panelL.load(std::memory_order_relaxed);
    int t = g_panelT.load(std::memory_order_relaxed);
    int r = g_panelR.load(std::memory_order_relaxed);
    int b = g_panelB.load(std::memory_order_relaxed);
    return (r > l && b > t && clientX >= l && clientX <= r && clientY >= t && clientY <= b);
}

// ---- UnityWndClass Subclass: Main-Thread Mono Tick + Menu-Rect Click/Wheel Block ----
static std::atomic<bool> g_wantTextCapture{false};
static std::atomic<int>  g_queuedChar[32]{};
static std::atomic<int>  g_charHead{0}, g_charTail{0};
static std::atomic<bool> g_btnDownFromWndProc{false};
static std::atomic<bool> g_clickFromWndProc{false};
static std::atomic<int>  g_clickClientX{0}, g_clickClientY{0};

static void PushChar(int ch) {
    int h = g_charHead.load(std::memory_order_relaxed);
    int next = (h + 1) & 31;
    if (next != g_charTail.load(std::memory_order_relaxed)) {
        g_queuedChar[h].store(ch, std::memory_order_relaxed);
        g_charHead.store(next, std::memory_order_release);
    }
}

static LRESULT CALLBACK GameWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_SK_TICK) {
        TickMainThread();
        return 0;
    }

    if (g_menuOpenAtom.load(std::memory_order_relaxed)) {
        // Hardware-speed zero-redraw drag while left button is held on the header bar
        if (g_draggingAtom.load(std::memory_order_relaxed)) {
            if (m == WM_MOUSEMOVE) {
                int cx = (short)LOWORD(lp), cy = (short)HIWORD(lp);
                RECT cr{}; GetClientRect(h, &cr);
                int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
                int mw = g_menuWAtom.load(std::memory_order_relaxed);
                int mh = g_menuHAtom.load(std::memory_order_relaxed);
                int nx = cx - g_dragOffXAtom.load(std::memory_order_relaxed);
                int ny = cy - g_dragOffYAtom.load(std::memory_order_relaxed);
                if (nx < 8) nx = 8;
                if (ny < 8) ny = 8;
                if (cw > mw + 16 && nx > cw - mw - 8) nx = cw - mw - 8;
                if (ch > mh + 16 && ny > ch - mh - 8) ny = ch - mh - 8;
                g_menuXAtom.store(nx, std::memory_order_relaxed);
                g_menuYAtom.store(ny, std::memory_order_relaxed);
                g_panelL.store(nx, std::memory_order_relaxed);
                g_panelT.store(ny, std::memory_order_relaxed);
                g_panelR.store(nx + mw, std::memory_order_relaxed);
                g_panelB.store(ny + mh, std::memory_order_relaxed);
                if (g_ov) {
                    POINT tl{0, 0}; ClientToScreen(h, &tl);
                    SetWindowPos(g_ov, HWND_TOPMOST, tl.x + nx - kShadowPad, tl.y + ny - kShadowPad,
                                 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER | SWP_ASYNCWINDOWPOS);
                }
                return 0;
            }
            if (m == WM_LBUTTONUP) {
                g_draggingAtom.store(false, std::memory_order_release);
                g_btnDownFromWndProc.store(false, std::memory_order_relaxed);
                return 0;
            }
        }

        auto ptInside = [&]() -> bool {
            POINT pt{};
            if (m == WM_MOUSEWHEEL) {
                pt.x = (short)LOWORD(lp);
                pt.y = (short)HIWORD(lp);
                ScreenToClient(h, &pt);
            } else {
                pt.x = (short)LOWORD(lp);
                pt.y = (short)HIWORD(lp);
            }
            return IsInsideMenuPanel(pt.x, pt.y);
        };

        switch (m) {
            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                if (ptInside()) {
                    int cx = (short)LOWORD(lp), cy = (short)HIWORD(lp);
                    int pl = g_panelL.load(std::memory_order_relaxed);
                    int pt = g_panelT.load(std::memory_order_relaxed);
                    int ll = g_langL.load(std::memory_order_relaxed);
                    int lt = g_langT.load(std::memory_order_relaxed);
                    int lr = g_langR.load(std::memory_order_relaxed);
                    int lb = g_langB.load(std::memory_order_relaxed);
                    bool inHeader = (cy >= pt && cy <= pt + 62);
                    bool inLang = (cx >= ll - 2 && cx <= lr + 2 && cy >= lt - 2 && cy <= lb + 2);
                    if (inHeader && !inLang && m == WM_LBUTTONDOWN) {
                        g_dragOffXAtom.store(cx - pl, std::memory_order_relaxed);
                        g_dragOffYAtom.store(cy - pt, std::memory_order_relaxed);
                        g_draggingAtom.store(true, std::memory_order_release);
                        g_btnDownFromWndProc.store(true, std::memory_order_relaxed);
                        return 0; // Native hardware drag started!
                    }
                    g_clickClientX.store(cx, std::memory_order_relaxed);
                    g_clickClientY.store(cy, std::memory_order_relaxed);
                    g_clickFromWndProc.store(true, std::memory_order_release);
                    g_btnDownFromWndProc.store(true, std::memory_order_relaxed);
                    return 0; // Block click from reaching shop UI
                }
                break;
            case WM_LBUTTONUP:
                if (g_btnDownFromWndProc.load(std::memory_order_relaxed)) {
                    g_btnDownFromWndProc.store(false, std::memory_order_relaxed);
                    return 0;
                }
                if (ptInside()) return 0;
                break;
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP:
            case WM_RBUTTONDBLCLK:
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP:
                if (ptInside()) return 0;
                break;
            case WM_MOUSEWHEEL:
                if (ptInside()) {
                    int delta = GET_WHEEL_DELTA_WPARAM(wp);
                    g_wheelAccum.fetch_add(delta, std::memory_order_relaxed);
                    return 0; // Block scroll from reaching game UI
                }
                break;
            case WM_CHAR:
                if (g_wantTextCapture.load(std::memory_order_relaxed)) {
                    PushChar((int)wp);
                    return 0;
                }
                break;
            case WM_KEYDOWN:
                if (wp == 'F' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                    g_focusGlobalSearch.store(true, std::memory_order_release);
                    return 0;
                }
                if (g_wantTextCapture.load(std::memory_order_relaxed)) {
                    if (wp == VK_BACK || wp == VK_RETURN || wp == VK_ESCAPE || wp == VK_UP || wp == VK_DOWN) {
                        PushChar(-(int)wp);
                        return 0;
                    }
                }
                break;
            default: break;
        }
    }
    return CallWindowProcW(g_origWndProc, h, m, wp, lp);
}

static LRESULT CALLBACK OverlayProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(h, m, wp, lp);
}

// ---- Dark-Glass Menu Shell (drawn in compact panel-local coordinates) ----
static void DrawMenu(Graphics& g, int clientW, int clientH, float mw, float mh) {
    ResetWidgets();
    g_uiLangRef = C.uiLang;

    g_menuW = mw; g_menuH = mh;
    g_menuWAtom.store((int)mw, std::memory_order_relaxed);
    g_menuHAtom.store((int)mh, std::memory_order_relaxed);

    int mxA = g_menuXAtom.load(std::memory_order_relaxed);
    int myA = g_menuYAtom.load(std::memory_order_relaxed);
    if (mxA < 0 || myA < 0) {
        mxA = (int)((clientW - mw) * 0.5f);
        myA = (int)((clientH - mh) * 0.5f);
    }
    mxA = std::max(8, std::min(std::max(8, clientW - (int)mw - 8), mxA));
    myA = std::max(8, std::min(std::max(8, clientH - (int)mh - 8), myA));
    g_menuX = (float)mxA; g_menuY = (float)myA;
    g_menuXAtom.store(mxA, std::memory_order_relaxed);
    g_menuYAtom.store(myA, std::memory_order_relaxed);

    // Publish exact rect in game-client coordinates for WndProc click/wheel blocking
    g_panelL.store(mxA, std::memory_order_relaxed);
    g_panelT.store(myA, std::memory_order_relaxed);
    g_panelR.store(mxA + (int)mw, std::memory_order_relaxed);
    g_panelB.store(myA + (int)mh, std::memory_order_relaxed);

    // Draw locally inside compact surface with kShadowPad margin
    const float x = (float)kShadowPad, y = (float)kShadowPad;

    // Outer 8px soft shadow + dark-glass panel
    FillRound(g, RectF(x - 8, y - 8, mw + 16, mh + 16), 18.f, Color(115, 0, 0, 0));
    FillRound(g, RectF(x, y, mw, mh), 12.f, Panel(248));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, mw - 1.f, mh - 1.f), 12.f, Color(165, 152, 130, 255), 1.5f);

    // Top 62px gradient header (entire header draggable EXCEPT language capsule)
    const float hh = 62.f;
    LinearGradientBrush grad(PointF(x, y), PointF(x + mw, y), Accent(115), Color(24, 139, 108, 255));
    {
        GraphicsPath p;
        float d = 24.f;
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + mw - d, y, d, d, 270, 90);
        p.AddLine(x + mw, y + hh, x, y + hh);
        p.CloseFigure();
        g.FillPath(&grad, &p);
    }
    FillRound(g, RectF(x + 1, y + hh - 1, mw - 2, 1), 0.5f, Color(90, 255, 255, 255));
    Text(g, T(L"深空当铺 · 实时修改器", L"深空當鋪 · 即時修改器", L"PROBABLY STOLEN MOD"),
         RectF(x + 20, y + 6, 420, 50), TextC(), g_fontB);

    // Top segmented language capsule: [ 简 | 繁 | EN ]
    const float lw = 150.f, lh = 34.f;
    float lx = x + mw - 386.f, ly = y + (hh - lh) * 0.5f;
    g_langL.store(mxA + (int)(lx - x), std::memory_order_relaxed);
    g_langT.store(myA + (int)(ly - y), std::memory_order_relaxed);
    g_langR.store(mxA + (int)(lx - x + lw), std::memory_order_relaxed);
    g_langB.store(myA + (int)(ly - y + lh), std::memory_order_relaxed);
    {
        FillRound(g, RectF(lx, ly, lw, lh), 10.f, Color(255, 26, 29, 42));
        StrokeRound(g, RectF(lx + 0.5f, ly + 0.5f, lw - 1.f, lh - 1.f), 10.f, Color(115, 165, 170, 215), 1.f);
        static const wchar_t* kLangs[3] = { L"简", L"繁", L"EN" };
        float pad = 3.f, swSeg = (lw - pad * 2.f) / 3.f;
        for (int i = 0; i < 3; ++i) {
            float sx = lx + pad + i * swSeg, sy = ly + pad, sh = lh - pad * 2.f;
            bool act = (C.uiLang == i), hov = MouseIn(sx, sy, swSeg, sh);
            if (act)      FillRound(g, RectF(sx, sy, swSeg, sh), 7.f, Color(255, 244, 245, 252));
            else if (hov) FillRound(g, RectF(sx, sy, swSeg, sh), 7.f, Color(90, 150, 156, 200));
            Text(g, kLangs[i], RectF(sx, sy, swSeg, sh),
                 act ? Color(255, 22, 24, 36) : (hov ? TextC() : Color(255, 176, 182, 208)),
                 act ? g_fontSB : g_fontS, true);
            if (Clicked(sx, sy, swSeg, sh)) { C.uiLang = i; g_uiLangRef = i; }
        }
    }

    GameSnapshot s = GetSnap();
    wchar_t vbuf[96];
    if (s.inGame) swprintf(vbuf, 96, T(L"v1.4.2  |  %d 信用点  |  第%d天", L"v1.4.2  |  %d 信用點  |  第%d天", L"v1.4.2  |  %d Cr  |  D%d"), s.cash, s.dateDay);
    else          swprintf(vbuf, 96, L"v1.4.2  |  %ls", s.monoReady ? T(L"主菜单", L"主選單", L"Menu") : T(L"初始化中", L"初始化中", L"Init"));
    Text(g, vbuf, RectF(x + mw - 228.f, y + 6.f, 208.f, 50.f), ValueC(), g_fontS, false, true);

    // Header dragging is now handled natively inside GameWndProc for zero-lag movement!

    // Left primary navigation bar (158px)
    const float sideW = 158.f;
    float sideY = y + hh, sideH = mh - hh;
    FillRound(g, RectF(x + 1.f, sideY, sideW, sideH - 1.f), 0.f, SideBg(248));
    FillRound(g, RectF(x + sideW, sideY, 1.f, sideH - 1.f), 0.f, Color(55, 160, 150, 255));

    float ny = sideY + 14.f;
    for (int i = 0; i < 6; ++i) {
        bool act = (g_mainCat == i), hov = MouseIn(x + 8.f, ny, sideW - 16.f, 44.f);
        if (act)      FillRound(g, RectF(x + 8.f, ny, sideW - 16.f, 44.f), 8.f, Accent(215));
        else if (hov) FillRound(g, RectF(x + 8.f, ny, sideW - 16.f, 44.f), 8.f, Color(255, 36, 40, 58));
        if (act)      FillRound(g, RectF(x + sideW - 6.f, ny + 8.f, 4.f, 28.f), 2.f, ValueC());
        Text(g, T(kNav[i].sc, kNav[i].tc, kNav[i].en), RectF(x + 18.f, ny, sideW - 30.f, 44.f),
             act ? TextC() : (hov ? TextC() : DimC()), g_font);
        if (Clicked(x + 8.f, ny, sideW - 16.f, 44.f)) {
            g_mainCat = i;
            g_tab = kNav[i].subs[g_catSub[i]].pageId;
            g_endingConfirm = 0;
        }
        ny += 50.f;
    }

    // Bottom shortcut hint card in sidebar
    TextWrap(g, T(L"INSERT: 菜单\nCtrl+F: 搜功能\nEND: 安全卸载\n滚轮: 翻页列表",
                  L"INSERT: 選單\nCtrl+F: 搜功能\nEND: 安全卸載\n滾輪: 翻頁列表",
                  L"INSERT: Menu\nCtrl+F: Search\nEND: Unload\nWheel: Scroll"),
             RectF(x + 16.f, y + mh - 90.f, sideW - 24.f, 80.f), Color(255, 155, 162, 190), g_fontXS);

    // Top secondary sub-tab bar (46px) + Global Search Bar
    float contentX = x + sideW + 1.f;
    float contentW = mw - sideW - 1.f;
    const float subH = 46.f;
    FillRound(g, RectF(contentX, sideY, contentW - 1.f, subH), 0.f, SubBarBg(246));
    FillRound(g, RectF(contentX, sideY + subH - 1.f, contentW - 1.f, 1.f), 0.f, Color(55, 160, 150, 255));

    const auto& cat = kNav[g_mainCat];
    float tx = contentX + 12.f;
    for (int i = 0; i < cat.subCnt; ++i) {
        bool act = (g_catSub[g_mainCat] == i);
        float tw = 128.f;
        bool hov = MouseIn(tx, sideY + 6.f, tw, subH - 12.f);
        if (hov && !act) FillRound(g, RectF(tx, sideY + 6.f, tw, subH - 12.f), 7.f, Color(65, 120, 118, 175));
        Text(g, T(cat.subs[i].sc, cat.subs[i].tc, cat.subs[i].en),
             RectF(tx, sideY + 2.f, tw, subH - 6.f), act ? TextC() : DimC(), g_fontSB, true);
        if (act) FillRound(g, RectF(tx + 16.f, sideY + subH - 4.f, tw - 32.f, 3.f), 1.5f, TextC());
        if (Clicked(tx, sideY + 4.f, tw, subH - 8.f)) {
            g_catSub[g_mainCat] = i;
            g_tab = cat.subs[i].pageId;
            g_endingConfirm = 0;
        }
        tx += tw + 6.f;
    }

    // Global feature search box anchored on the right side of the sub-tab bar
    float clearW = 28.f;
    float maxSearchW = contentW - (tx - contentX) - clearW - 22.f;
    float searchW = std::max(180.f, std::min(360.f, maxSearchW));
    float searchX = contentX + contentW - searchW - clearW - 14.f;
    float searchY = sideY + (subH - 30.f) * 0.5f;
    TextInputBox(g, searchX, searchY, searchW,
                 T(L"搜索全部功能 (Ctrl+F / 拼音)...", L"搜尋全部功能 (Ctrl+F / 拼音)...", L"Search features (Ctrl+F)..."),
                 &g_globalSearchBuf, 40, 30.f);
    if (Button(g, searchX + searchW + 4.f, searchY, clearW, L"×", 30.f, false, false, g_globalSearchBuf.empty())) {
        g_globalSearchBuf.clear();
        g_globalSearchScroll = 0;
        g_globalSearchSel = 0;
        if (g_editTextPtr == &g_globalSearchBuf) g_editTextPtr = nullptr;
    }

    // Compute live search matches & floating dropdown bounds
    bool searchOpen = !g_globalSearchBuf.empty();
    std::vector<FeatureHit> hits;
    float dropX = 0.f, dropY = sideY + subH + 2.f, dropW = 0.f, dropH = 0.f;
    int maxVis = 9;
    if (searchOpen) {
        hits = SearchFeatures(g_globalSearchBuf, C.uiLang);
        if (g_globalSearchSel >= (int)hits.size()) g_globalSearchSel = hits.empty() ? 0 : (int)hits.size() - 1;
        if (g_globalSearchSel < 0) g_globalSearchSel = 0;
        dropW = std::min(contentW - 28.f, std::max(searchW + clearW + 140.f, 520.f));
        dropX = std::max(contentX + 14.f, contentX + contentW - dropW - 14.f);
        dropH = hits.empty() ? 68.f : (34.f + (float)std::min((int)hits.size(), maxVis) * 38.f + 8.f);
    }

    // Click & wheel isolation so interacting with dropdown NEVER clicks underlying page controls
    bool savedClick = g_clickLatch;
    int savedWheel = g_frameWheel;
    bool blockUnderlying = searchOpen && (MouseIn(dropX, dropY, dropW, dropH) || g_globalSearchEnter);
    if (blockUnderlying) {
        g_clickLatch = false;
        g_frameWheel = 0;
    }

    // Active tab body
    DrawMenuContent(g, contentX + 14.f, sideY + subH + 12.f, contentW - 28.f, mh - hh - subH - 24.f, s);

    if (blockUnderlying) {
        g_clickLatch = savedClick;
        g_frameWheel = savedWheel;
    }

    // Floating highlight banner after jumping to a feature (4s auto-fade)
    if (!searchOpen && g_highlightUntil > GetTickCount64() && !g_highlightTitle.empty()) {
        std::wstring hl = std::wstring(T(L"◎ 已定位: ", L"◎ 已定位: ", L"◎ Located: ")) + g_highlightTitle;
        float hw = std::min(contentW - 40.f, 480.f);
        float hx = contentX + (contentW - hw) * 0.5f;
        float hy = y + mh - 46.f;
        FillRound(g, RectF(hx, hy, hw, 30.f), 8.f, Color(235, 36, 30, 62));
        StrokeRound(g, RectF(hx + 0.5f, hy + 0.5f, hw - 1.f, 29.f), 8.f, Accent(235), 1.4f);
        Text(g, hl.c_str(), RectF(hx + 12.f, hy, hw - 24.f, 30.f), ValueC(), g_fontS, true);
    }

    // Render Global Search Dropdown overlay on top of page cards
    if (searchOpen) {
        if (MouseIn(dropX, dropY, dropW, dropH) && g_frameWheel != 0) {
            g_globalSearchScroll -= (g_frameWheel > 0) ? 2 : -2;
            if (g_globalSearchScroll < 0) g_globalSearchScroll = 0;
        }
        int maxScr = std::max(0, (int)hits.size() - maxVis);
        if (g_globalSearchScroll > maxScr) g_globalSearchScroll = maxScr;

        // Soft drop shadow + glass panel
        FillRound(g, RectF(dropX - 4.f, dropY + 2.f, dropW + 8.f, dropH + 8.f), 12.f, Color(145, 0, 0, 0));
        FillRound(g, RectF(dropX, dropY, dropW, dropH), 10.f, Color(252, 20, 23, 35));
        StrokeRound(g, RectF(dropX + 0.5f, dropY + 0.5f, dropW - 1.f, dropH - 1.f), 10.f, Accent(215), 1.4f);

        wchar_t hdr[128];
        swprintf(hdr, 128, T(L"匹配 %zu 项  ·  点击或回车跳转  (↑↓ 选择 / ESC 清空)",
                             L"匹配 %zu 項  ·  點擊或 Enter 跳轉  (↑↓ 選擇 / ESC 清空)",
                             L"%zu match(es)  ·  Click or Enter to jump  (↑↓ / ESC)"), hits.size());
        Text(g, hdr, RectF(dropX + 12.f, dropY + 4.f, dropW - 24.f, 24.f), SecC(), g_fontXS);
        FillRound(g, RectF(dropX + 10.f, dropY + 30.f, dropW - 20.f, 1.f), 0.5f, Color(75, 160, 150, 255));

        if (hits.empty()) {
            Text(g, T(L"未找到匹配功能，试试关键词/拼音/英文 (如 养鼠、x10、vip、xray)",
                      L"未找到匹配功能，試試關鍵詞/拼音/英文",
                      L"No matches. Try keywords / pinyin / EN (e.g. rat, x10, vip, xray)"),
                 RectF(dropX + 14.f, dropY + 34.f, dropW - 28.f, 28.f), DimC(), g_fontS);
            g_globalSearchEnter = false;
        } else {
            if (g_globalSearchEnter) {
                g_globalSearchEnter = false;
                if (g_globalSearchSel >= 0 && g_globalSearchSel < (int)hits.size()) {
                    JumpToFeature(*hits[g_globalSearchSel].entry);
                }
            } else {
                float ry = dropY + 36.f;
                for (int i = g_globalSearchScroll; i < (int)hits.size() && i < g_globalSearchScroll + maxVis; ++i) {
                    const FeatureEntry& e = *hits[i].entry;
                    bool hov = MouseIn(dropX + 8.f, ry, dropW - 16.f, 34.f);
                    bool sel = (i == g_globalSearchSel);
                    if (sel || hov) {
                        FillRound(g, RectF(dropX + 8.f, ry, dropW - 16.f, 34.f), 7.f,
                                  sel ? Color(240, 82, 66, 158) : Color(210, 44, 48, 72));
                        StrokeRound(g, RectF(dropX + 8.5f, ry + 0.5f, dropW - 17.f, 33.f), 7.f,
                                    sel ? ValueC(210) : Color(90, 180, 175, 255), 1.f);
                    }
                    const float pathW = 190.f;
                    Text(g, FeatureTitle(e, C.uiLang), RectF(dropX + 16.f, ry, dropW - pathW - 36.f, 34.f),
                         TextC(), g_fontS);
                    wchar_t pbuf[96];
                    swprintf(pbuf, 96, L"%ls → %ls",
                             T(kNav[e.mainCat].sc, kNav[e.mainCat].tc, kNav[e.mainCat].en),
                             T(kNav[e.mainCat].subs[e.subIdx].sc, kNav[e.mainCat].subs[e.subIdx].tc, kNav[e.mainCat].subs[e.subIdx].en));
                    Text(g, pbuf, RectF(dropX + dropW - pathW - 16.f, ry, pathW, 34.f), ValueC(), g_fontXS, false, true);
                    if (Clicked(dropX + 8.f, ry, dropW - 16.f, 34.f)) {
                        JumpToFeature(e);
                        break;
                    }
                    ry += 38.f;
                }
            }
        }
        // Close search focus when clicking completely outside search bar & dropdown
        if (savedClick && !MouseIn(searchX, searchY, searchW + clearW + 6.f, 32.f) && !MouseIn(dropX, dropY, dropW, dropH)) {
            if (g_editTextPtr == &g_globalSearchBuf) g_editTextPtr = nullptr;
        }
    } else {
        g_globalSearchEnter = false;
    }

    DrawTooltipAndToast(g, x, y, mw, mh);
}

static void RenderFrame() {
    if (!g_game || !g_ov) return;
    if (!g_menuOpen) {
        if (IsWindowVisible(g_ov)) ShowWindow(g_ov, SW_HIDE);
        g_panelL.store(0); g_panelT.store(0); g_panelR.store(0); g_panelB.store(0);
        return;
    }
    // Zero-redraw fast path while hardware-dragging via GameWndProc!
    if (g_draggingAtom.load(std::memory_order_relaxed)) return;

    RECT cr{};
    GetClientRect(g_game, &cr);
    int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
    if (cw <= 0 || ch <= 0) return;

    float mw = std::min(1040.f, (float)cw - 40.f);
    float mh = std::min(780.f, (float)ch - 40.f);
    int surfW = (int)mw + kShadowPad * 2;
    int surfH = (int)mh + kShadowPad * 2;
    if (!EnsureSurface(surfW, surfH)) return;

    memset(g_bits, 0, (size_t)surfW * (size_t)surfH * 4);
    Graphics g(g_mdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    DrawMenu(g, cw, ch, mw, mh);
    NormalizeDibAlpha(g_bits, surfW, surfH);

    POINT tl{0, 0};
    ClientToScreen(g_game, &tl);
    int dstX = tl.x + g_panelL.load(std::memory_order_relaxed) - kShadowPad;
    int dstY = tl.y + g_panelT.load(std::memory_order_relaxed) - kShadowPad;

    POINT ptSrc{0, 0}, ptDst{dstX, dstY};
    SIZE sz{surfW, surfH};
    BLENDFUNCTION bf{};
    bf.BlendOp = AC_SRC_OVER;
    bf.SourceConstantAlpha = 255;
    bf.AlphaFormat = AC_SRC_ALPHA;
    if (!IsWindowVisible(g_ov)) ShowWindow(g_ov, SW_SHOWNOACTIVATE);
    UpdateLayeredWindow(g_ov, nullptr, &ptDst, &sz, g_mdc, &ptSrc, 0, &bf, ULW_ALPHA);
}

static void ProcessTextAndNumericInput() {
    if (g_focusGlobalSearch.exchange(false, std::memory_order_acquire)) {
        CommitNumericEdit();
        g_bindKeyPtr = nullptr;
        g_editTextPtr = &g_globalSearchBuf;
        g_editTextMax = 40;
    }
    bool wantText = (g_editTextPtr != nullptr);
    g_wantTextCapture.store(wantText, std::memory_order_relaxed);
    if (wantText) {
        while (g_charTail.load(std::memory_order_relaxed) != g_charHead.load(std::memory_order_acquire)) {
            int t = g_charTail.load(std::memory_order_relaxed);
            int ch = g_queuedChar[t].load(std::memory_order_relaxed);
            g_charTail.store((t + 1) & 31, std::memory_order_release);
            bool isGlobal = (g_editTextPtr == &g_globalSearchBuf);
            if (ch < 0) {
                int vk = -ch;
                if (vk == VK_BACK && !g_editTextPtr->empty()) {
                    g_editTextPtr->pop_back();
                    if (isGlobal) { g_globalSearchSel = 0; g_globalSearchScroll = 0; }
                } else if (vk == VK_UP && isGlobal) {
                    if (g_globalSearchSel > 0) g_globalSearchSel--;
                    if (g_globalSearchSel < g_globalSearchScroll) g_globalSearchScroll = g_globalSearchSel;
                } else if (vk == VK_DOWN && isGlobal) {
                    g_globalSearchSel++;
                    if (g_globalSearchSel >= g_globalSearchScroll + 9) g_globalSearchScroll = g_globalSearchSel - 8;
                } else if (vk == VK_RETURN) {
                    if (isGlobal && !g_globalSearchBuf.empty()) g_globalSearchEnter = true;
                    else g_editTextPtr = nullptr;
                } else if (vk == VK_ESCAPE) {
                    if (isGlobal) { g_globalSearchBuf.clear(); g_globalSearchSel = 0; g_globalSearchScroll = 0; }
                    g_editTextPtr = nullptr;
                }
            } else if (ch >= 32 && g_editTextPtr && g_editTextPtr->size() < g_editTextMax) {
                g_editTextPtr->push_back((wchar_t)ch);
                if (isGlobal) { g_globalSearchSel = 0; g_globalSearchScroll = 0; }
            }
        }
    }
    if (g_editFloatPtr) {
        auto edge = [&](int vk) {
            SHORT ks = GetAsyncKeyState(vk);
            bool nk = (ks & 0x8000) != 0;
            bool fire = (nk && !g_numPrev[vk]) || ((ks & 1) && !nk && !g_numPrev[vk]);
            g_numPrev[vk] = nk;
            return fire;
        };
        for (int d = 0; d <= 9; ++d) {
            if ((edge('0' + d) || edge(VK_NUMPAD0 + d)) && g_editBuf.size() < 12) {
                g_editBuf.push_back((char)('0' + d));
                ApplyLiveNumericBuf();
            }
        }
        if ((edge(VK_OEM_MINUS) || edge(VK_SUBTRACT)) && g_editBuf.empty()) {
            g_editBuf.push_back('-');
        }
        if ((edge(VK_OEM_PERIOD) || edge(VK_DECIMAL)) && g_editBuf.find('.') == std::string::npos && g_editBuf.size() < 12) {
            g_editBuf.push_back('.');
            ApplyLiveNumericBuf();
        }
        if (edge(VK_BACK) && !g_editBuf.empty()) { g_editBuf.pop_back(); ApplyLiveNumericBuf(); }
        if (edge(VK_RETURN) || edge(VK_ESCAPE)) CommitNumericEdit();
    }
}

static void CheckGlobalHotkeys() {
    if (g_bindKeyPtr || g_editFloatPtr || g_editTextPtr) return;
    auto fire = [&](int vk, ActionId act, int iArg = 0) {
        if (vk <= 0 || vk >= 255) return;
        SHORT s = GetAsyncKeyState(vk);
        int k = (s & 0x8000) != 0;
        if ((k && !g_hkPrev[vk]) || ((s & 1) && !k && !g_hkPrev[vk])) {
            if (act != ACT_NONE) QueueAction(act, iArg);
        }
        g_hkPrev[vk] = k;
    };
    fire(C.hkAddCash, ACT_ADD_CASH, (int)C.cashDelta);
    fire(C.hkAppraiseAll, ACT_APPRAISE_ALL);
    fire(C.hkLaunderAll, ACT_LAUNDER_ALL);
    fire(C.hkClearCrime, ACT_CLEAR_CRIME);
    fire(C.hkHealAll, ACT_HEAL_PLAYER_ALL);
    fire(C.hkNextClient, ACT_NEXT_CLIENT);
    if (C.hkTogglePause > 0 && C.hkTogglePause < 255) {
        SHORT s = GetAsyncKeyState(C.hkTogglePause); int k = (s & 0x8000) != 0;
        if (k && !g_hkPrev[C.hkTogglePause]) {
            C.timeScale = (C.timeScale < 0.05f) ? 1.f : 0.f;
            QueueAction(ACT_APPLY_TIMESCALE);
        }
        g_hkPrev[C.hkTogglePause] = k;
    }
    if (C.hkInstantArrive > 0 && C.hkInstantArrive < 255) {
        SHORT s = GetAsyncKeyState(C.hkInstantArrive); int k = (s & 0x8000) != 0;
        if (k && !g_hkPrev[C.hkInstantArrive]) C.instantClientMove = !C.instantClientMove;
        g_hkPrev[C.hkInstantArrive] = k;
    }
}

static DWORD WINAPI WorkerThread(LPVOID) {
    // Per-monitor DPI awareness V2 on overlay thread
    typedef BOOL (WINAPI* SetDpiFn)(HANDLE);
    if (HMODULE u32 = GetModuleHandleW(L"user32.dll")) {
        auto fn = (SetDpiFn)(void*)GetProcAddress(u32, "SetThreadDpiAwarenessContext");
        if (fn) fn((HANDLE)-4);
    }

    LogInit();
    LogMsg("ProbablyStolenMod v1.4.2 starting (PID=%lu)", (unsigned long)GetCurrentProcessId());

    HANDLE hAliveMtx = CreateMutexW(nullptr, TRUE, L"Local\\ProbablyStolenMod_Alive");
    HANDLE hUnloadEv = CreateEventW(nullptr, TRUE, FALSE, L"Local\\ProbablyStolenMod_Unload");

    LoadConfig();

    GdiplusStartupInput gsi;
    GdiplusStartup(&g_gdiplus, &gsi, nullptr);
    InitFonts();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = g_self;
    wc.lpszClassName = L"ProbablyStolenModOverlay";
    RegisterClassExW(&wc);

    g_ov = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
        L"ProbablyStolenModOverlay", L"ProbablyStolenMod",
        WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, g_self, nullptr);
    ShowWindow(g_ov, SW_SHOWNOACTIVATE);

    g_game = FindUnityWindow();
    if (!g_game) {
        for (int i = 0; i < 40 && !g_game && g_running; ++i) {
            Sleep(150);
            g_game = FindUnityWindow();
        }
    }
    if (g_game) {
        g_origWndProc = (WNDPROC)SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)GameWndProc);
        LogMsg("Subclassed UnityWndClass=%p origWndProc=%p", (void*)g_game, (void*)g_origWndProc);
    } else {
        LogMsg("WARN: UnityWndClass not found!");
    }

    ULONGLONG lastTickPost = 0, lastRender = 0, lastLog = 0;
    while (g_running && !g_unloadRequested.load(std::memory_order_relaxed)) {
        ULONGLONG now = GetTickCount64();

        MSG msg{};
        while (PeekMessageW(&msg, g_ov, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        if (hUnloadEv && WaitForSingleObject(hUnloadEv, 0) == WAIT_OBJECT_0) {
            LogMsg("Unload event signaled");
            g_unloadRequested.store(true);
            break;
        }
        SHORT sEnd = GetAsyncKeyState(VK_END);
        int kEnd = (sEnd & 0x8000) != 0;
        if (kEnd && !g_hkPrev[VK_END]) {
            LogMsg("END key pressed");
            g_unloadRequested.store(true);
            break;
        }
        g_hkPrev[VK_END] = kEnd;

        SHORT sIns = GetAsyncKeyState(VK_INSERT);
        int kIns = (sIns & 0x8000) != 0;
        if (kIns && !g_hkPrev[VK_INSERT]) {
            g_menuOpen = !g_menuOpen;
            g_menuOpenAtom.store(g_menuOpen, std::memory_order_relaxed);
            if (!g_menuOpen) { CancelAllEdits(); g_draggingAtom.store(false, std::memory_order_relaxed); }
            g_clickLatch = false;
            g_dragRow = -1;
        }
        g_hkPrev[VK_INSERT] = kIns;

        // Cursor position in compact panel-local coordinates (matches DrawMenu origin at kShadowPad)
        int pl = g_panelL.load(std::memory_order_relaxed);
        int ptTop = g_panelT.load(std::memory_order_relaxed);
        if (g_game) {
            POINT pt{};
            GetCursorPos(&pt);
            ScreenToClient(g_game, &pt);
            g_mx = pt.x - pl + kShadowPad;
            g_my = pt.y - ptTop + kShadowPad;
        }
        g_mprev = g_mdown;
        g_mdown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        if (!g_mdown) {
            g_dragRow = -1;
            g_draggingAtom.store(false, std::memory_order_relaxed);
        }

        if (g_clickFromWndProc.exchange(false, std::memory_order_acquire)) {
            g_clickLatch = true;
            g_clickX = g_clickClientX.load(std::memory_order_relaxed) - pl + kShadowPad;
            g_clickY = g_clickClientY.load(std::memory_order_relaxed) - ptTop + kShadowPad;
        }
        g_frameWheel = g_wheelAccum.exchange(0, std::memory_order_relaxed);

        // Hotkey capture
        if (g_menuOpen && g_bindKeyPtr && !g_mdown) {
            for (int vk = 8; vk < 254; ++vk) {
                if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) continue;
                if (GetAsyncKeyState(vk) & 0x8000) {
                    if (vk != VK_ESCAPE) {
                        *g_bindKeyPtr = (vk == VK_DELETE || vk == VK_BACK) ? 0 : vk;
                    }
                    g_bindKeyPtr = nullptr;
                    g_hkPrev[vk] = 1;
                    break;
                }
            }
        }
        if (g_menuOpen) ProcessTextAndNumericInput();
        else g_wantTextCapture.store(false, std::memory_order_relaxed);
        CheckGlobalHotkeys();

        // Dispatch main-thread Mono tick (~20 Hz when idle, immediate on queued action)
        bool hasAct = false;
        {
            std::lock_guard<std::mutex> lk(g_actMtx);
            hasAct = !g_actQueue.empty();
        }
        if (g_game && g_origWndProc && (hasAct || now - lastTickPost >= 50)) {
            lastTickPost = now;
            PostMessageW(g_game, WM_SK_TICK, 0, 0);
        }

        // Render overlay (~60fps when open, idle when hidden)
        ULONGLONG renderInt = g_menuOpen ? 16 : 60;
        if (now - lastRender >= renderInt) {
            lastRender = now;
            RenderFrame();
        }

        if (now - lastLog >= 2500) {
            lastLog = now;
            GameSnapshot s = GetSnap();
            LogMsg("Status: mono=%d inGame=%d mtTicks=%llu exc=%llu cash=%d factions=%zu netUpg=%zu",
                   s.monoReady ? 1 : 0, s.inGame ? 1 : 0, (unsigned long long)s.mtTicks,
                   (unsigned long long)s.excCount, s.cash, s.factions.size(), s.netUpgrades.size());
        }
        Sleep(g_menuOpen ? 4 : 10);
    }

    // ---- Ordered Safe Unload Sequence ----
    g_menuOpen = false;
    g_menuOpenAtom.store(false, std::memory_order_relaxed);
    g_wantTextCapture.store(false, std::memory_order_relaxed);
    C.lockCash = C.lockNoRent = C.lockNoLoan = C.autoPauseMenu = false;
    C.bargainAlwaysWin = C.richWhaleMode = C.noInspection = C.lockNoRepLoss = false;
    C.combatGodMode = C.combatInfAP = C.lockHealthy = false;
    C.autoAppraiseLaunder = C.autoCareFarmTech = false;
    g_draggingAtom.store(false, std::memory_order_relaxed);
    g_unloadRequested.store(true);

    if (g_game && g_origWndProc) {
        PostMessageW(g_game, WM_SK_TICK, 0, 0);
        for (int i = 0; i < 20 && !g_unloadDone.load(); ++i) Sleep(10);
        Sleep(120);
        SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)g_origWndProc);
        Sleep(100);
    }

    if (g_ov) { DestroyWindow(g_ov); g_ov = nullptr; }
    UnregisterClassW(L"ProbablyStolenModOverlay", g_self);
    ShutdownGdi();
    if (g_gdiplus) { GdiplusShutdown(g_gdiplus); g_gdiplus = 0; }
    LogMsg("Clean unload complete.");
    if (g_logFile) { fclose(g_logFile); g_logFile = nullptr; }
    if (hAliveMtx) { ReleaseMutex(hAliveMtx); CloseHandle(hAliveMtx); }
    if (hUnloadEv) CloseHandle(hUnloadEv);

    FreeLibraryAndExitThread(g_self, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE th = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
