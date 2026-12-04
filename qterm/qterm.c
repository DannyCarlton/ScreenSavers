/*
 * QTerm Workstation Screensaver
 * The Ops Console panels as they would have looked on a 1980s monochrome terminal: every
 * panel is drawn into a low-resolution "Hercules" frame buffer (about 360 lines, tall pixels)
 * with the IBM 8x8 character set, then shown as green, amber or white phosphor with a soft
 * glow around every letter, a short afterglow and optional scan lines. Each monitor runs its
 * own set of panels; layouts are erased and redrawn every 25-40 seconds and the picture
 * drifts slightly, so nothing stays put. Everything shown is randomly generated.
 *
 * The panel code is shared with Ops Console (../ops-console). softgdi.h redirects its GDI
 * calls to a software renderer, qchrome.h replaces its frames and header, and phosphor.h
 * produces the CRT picture.
 *
 *   /s            run full screen
 *   /p <hwnd>     draw in the Screen Saver Settings preview box
 *   /c[:<hwnd>]   settings dialog (also when run with no arguments)
 */
#define QRETRO
#define RECONF_SECONDS 1.5   /* time for the shell prompt between layouts */

#define WIN32_LEAN_AND_MEAN
#if defined(WEBGDI)
#include "gdiweb.h"
#elif defined(LINUXGDI)
#include "gdilinux.h"
#else
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "softgdi.h"
#include "../ops-console/common.h"
#include "../ops-console/mods_ops.h"
#include "../ops-console/mods_bio.h"
#include "../ops-console/mods_eng.h"
#include "../ops-console/mods_code.h"
#include "qchrome.h"
#include "../ops-console/layout.h"
#include "phosphor.h"

/* the rest of this file talks to the real Windows GDI */
#undef CreatePen
#undef CreateSolidBrush
#undef CreateFontA
#undef GetStockObject
#undef SelectObject
#undef DeleteObject
#undef MoveToEx
#undef LineTo
#undef Polyline
#undef Polygon
#undef Rectangle
#undef Ellipse
#undef FillRect
#undef SetTextColor
#undef SetBkMode
#undef SetStretchBltMode
#undef SetBrushOrgEx
#undef TextOutA
#undef GetTextExtentPoint32A
#undef GetTextMetricsA
#undef SaveDC
#undef RestoreDC
#undef IntersectClipRect
#undef StretchDIBits

/* ------------------------------------------------------------------ settings */
/* phosphor: 0 green, 1 amber, 2 white, 3 alternate green / amber by monitor, 4 random each start */
static int g_phos = 0, g_bright = 0, g_scan = 1, g_glow = 1, g_night = 1;
static const double BRIGHT[3] = { 1.0, 0.75, 0.5 };
#define NIGHT_FACTOR 0.55

/* one monitor: its panels, its frame buffer and its phosphor */
typedef struct {
    Dash d;
    Phos p;
    SgDC dc;
    int x, y, tube;
    double bright;
} Screen;

static int TubeFor(int idx, unsigned seed)
{
    switch (g_phos) {
    case 1: return PH_AMBER;
    case 2: return PH_WHITE;
    case 3: return idx % 2 ? PH_AMBER : PH_GREEN;
    case 4: return (int)((seed >> 9) % 3);
    }
    return PH_GREEN;
}

static Screen *ScreenNew(int x, int y, int w, int h, int mini, unsigned seed, int tube)
{
    Screen *s = (Screen *)calloc(1, sizeof(Screen));
    RECT vr;
    if (!s) return NULL;
    s->x = x; s->y = y; s->tube = tube;
    s->bright = BRIGHT[g_bright < 0 || g_bright > 2 ? 0 : g_bright];
    if (!PhosInit(&s->p, w, h, mini, tube, s->bright, g_scan, g_glow)) return NULL;
    sg_Init(&s->dc, s->p.drive, s->p.vw, s->p.vh);
    SetRect(&vr, 0, 0, s->p.vw, s->p.vh);
    DashInit(&s->d, vr, mini, seed, (HDC)(void *)&s->dc);
    return s;
}

static void ScreenFrame(Screen *s, double dt, DWORD *bits, int pitch)
{
    DashUpdate(&s->d, dt);
    sg_ResetClip(&s->dc);
    DashRender((HDC)(void *)&s->dc, &s->d);
    PhosFrame(&s->p, dt, bits + (size_t)s->y * pitch + s->x, pitch);
}

/* dimmer between 10 PM and 6 AM local time */
static void ScreenNight(Screen *s, int night)
{
    PhosPalette(&s->p, s->tube, s->bright * (night ? NIGHT_FACTOR : 1.0));
}

#if !defined(SHIM) && !defined(WEBGDI) && !defined(LINUXGDI)
#include "qresource.h"

static const char *REGKEY = "Software\\QTermScreensaver";

static void LoadSettings(void)
{
    HKEY k;
    DWORD v, sz;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, REGKEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        sz = sizeof v; if (RegQueryValueExA(k, "Tube", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS && v < 5) g_phos = (int)v;
        sz = sizeof v; if (RegQueryValueExA(k, "Speed", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS && v < 3) g_speedIdx = (int)v;
        sz = sizeof v; if (RegQueryValueExA(k, "Brightness", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS && v < 3) g_bright = (int)v;
        sz = sizeof v; if (RegQueryValueExA(k, "AllMonitors", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS) g_allMon = v ? 1 : 0;
        sz = sizeof v; if (RegQueryValueExA(k, "Scanlines", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS) g_scan = v ? 1 : 0;
        sz = sizeof v; if (RegQueryValueExA(k, "Glow", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS) g_glow = v ? 1 : 0;
        sz = sizeof v; if (RegQueryValueExA(k, "NightDim", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS) g_night = v ? 1 : 0;
        RegCloseKey(k);
    }
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
}

static void SaveSettings(void)
{
    HKEY k;
    DWORD v;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, REGKEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) == ERROR_SUCCESS) {
        v = (DWORD)g_phos;     RegSetValueExA(k, "Tube", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_speedIdx; RegSetValueExA(k, "Speed", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_bright;   RegSetValueExA(k, "Brightness", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_allMon;   RegSetValueExA(k, "AllMonitors", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_scan;     RegSetValueExA(k, "Scanlines", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_glow;     RegSetValueExA(k, "Glow", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_night;    RegSetValueExA(k, "NightDim", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        RegCloseKey(k);
    }
}

/* ------------------------------------------------------------- window glue */
static Screen *g_s[MAXDASH];
static int g_ns, g_w, g_h, g_preview, g_mInit, g_isNight = -1;
static HDC g_mem;
static HBITMAP g_bmp;
static DWORD *g_bits;
static POINT g_m0;
static DWORD g_start, g_nightCheck;
static LARGE_INTEGER g_freq, g_last;

typedef struct { RECT r[MAXDASH]; int prim[MAXDASH]; int n; } MonList;

static BOOL CALLBACK MonEnum(HMONITOR hm, HDC hdc, LPRECT lr, LPARAM lp)
{
    MonList *ml = (MonList *)lp;
    MONITORINFO mi;
    (void)hdc; (void)lr;
    if (ml->n >= MAXDASH) return FALSE;
    mi.cbSize = sizeof mi;
    if (GetMonitorInfoA(hm, &mi)) {
        ml->r[ml->n] = mi.rcMonitor;
        ml->prim[ml->n] = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
        ml->n++;
    }
    return TRUE;
}

/* primary first, then the rest left-to-right, top-to-bottom */
static void SortMonitors(MonList *ml)
{
    int i, j;
    for (i = 0; i < ml->n; i++)
        for (j = i + 1; j < ml->n; j++) {
            int swap = 0;
            if (ml->prim[j] && !ml->prim[i]) swap = 1;
            else if (ml->prim[i] == ml->prim[j] &&
                     (ml->r[j].left < ml->r[i].left || (ml->r[j].left == ml->r[i].left && ml->r[j].top < ml->r[i].top))) swap = 1;
            if (swap) {
                RECT t = ml->r[i]; int p = ml->prim[i];
                ml->r[i] = ml->r[j]; ml->prim[i] = ml->prim[j];
                ml->r[j] = t; ml->prim[j] = p;
            }
        }
}

static void CheckNight(void)
{
    SYSTEMTIME st;
    int night, i;
    if (!g_night || g_preview) return;
    if (g_isNight >= 0 && GetTickCount() - g_nightCheck < 30000) return;
    g_nightCheck = GetTickCount();
    GetLocalTime(&st);
    night = st.wHour >= 22 || st.wHour < 6;
    if (night == g_isNight) return;
    g_isNight = night;
    for (i = 0; i < g_ns; i++) ScreenNight(g_s[i], night);
}

static void Tick(HWND hw)
{
    LARGE_INTEGER now;
    double dt;
    int i;
    QueryPerformanceCounter(&now);
    dt = (double)(now.QuadPart - g_last.QuadPart) / (double)g_freq.QuadPart;
    g_last = now;
    if (dt > 0.1) dt = 0.1;
    if (dt < 0) dt = 0;
    CheckNight();
    GdiFlush();
    for (i = 0; i < g_ns; i++) ScreenFrame(g_s[i], dt, g_bits, g_w);
    InvalidateRect(hw, NULL, FALSE);
}

static LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        SetTimer(hw, 1, g_preview ? 50 : 30, NULL);
        return 0;
    case WM_TIMER:
        Tick(hw);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hw, &ps);
        BitBlt(dc, 0, 0, g_w, g_h, g_mem, 0, 0, SRCCOPY);
        EndPaint(hw, &ps);
        return 0; }
    case WM_SETCURSOR:
        if (!g_preview) { SetCursor(NULL); return TRUE; }
        break;
    case WM_MOUSEMOVE:
        if (!g_preview) {
            POINT p;
            GetCursorPos(&p);
            if (!g_mInit) { g_m0 = p; g_mInit = 1; }
            else if (abs(p.x - g_m0.x) > 8 || abs(p.y - g_m0.y) > 8) PostMessage(hw, WM_CLOSE, 0, 0);
        }
        return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
    case WM_MOUSEWHEEL:
        if (!g_preview) PostMessage(hw, WM_CLOSE, 0, 0);
        return 0;
    case WM_ACTIVATEAPP:
        if (!g_preview && !wp && GetTickCount() - g_start > 1000) PostMessage(hw, WM_CLOSE, 0, 0);
        return 0;
    case WM_SYSCOMMAND:
        if (!g_preview && ((wp & 0xFFF0) == SC_SCREENSAVE || (wp & 0xFFF0) == SC_MONITORPOWER)) return 0;
        break;
    case WM_DESTROY:
        KillTimer(hw, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hw, msg, wp, lp);
}

static int RunSaver(HINSTANCE hi, HWND parent)
{
    WNDCLASSA wc;
    HWND hw;
    MSG msg;
    HDC sdc;
    BITMAPINFO bi;
    int vx, vy, i, k, nActive = 0;
    MonList ml;
    unsigned seed = GetTickCount() * 2654435761u;

    RetroTheme();
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "QTermSaver";
    wc.hCursor = parent ? LoadCursor(NULL, IDC_ARROW) : NULL;
    RegisterClassA(&wc);

    if (parent) {
        RECT pr;
        GetClientRect(parent, &pr);
        vx = vy = 0;
        g_w = IMAX(1, pr.right);
        g_h = IMAX(1, pr.bottom);
        g_ns = 1;
        g_s[0] = ScreenNew(0, 0, g_w, g_h, 1, seed, TubeFor(0, seed));
        if (!g_s[0]) return 1;
        SetPool(&g_s[0]->d, 0, 1);
        DashStart(&g_s[0]->d);
    } else {
        vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        g_w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        g_h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (g_w <= 0 || g_h <= 0) { vx = vy = 0; g_w = GetSystemMetrics(SM_CXSCREEN); g_h = GetSystemMetrics(SM_CYSCREEN); }
        memset(&ml, 0, sizeof ml);
        EnumDisplayMonitors(NULL, NULL, MonEnum, (LPARAM)&ml);
        if (ml.n == 0) { ml.n = 1; ml.prim[0] = 1; SetRect(&ml.r[0], vx, vy, vx + g_w, vy + g_h); }
        SortMonitors(&ml);
        for (i = 0; i < ml.n; i++) if (g_allMon || i == 0) nActive++;
        for (i = 0, k = 0; i < ml.n; i++) {
            RECT r = ml.r[i];
            Screen *s;
            OffsetRect(&r, -vx, -vy);
            /* keep each monitor inside the desktop bitmap */
            if (r.left < 0) r.left = 0;
            if (r.top < 0) r.top = 0;
            if (r.right > g_w) r.right = g_w;
            if (r.bottom > g_h) r.bottom = g_h;
            if (r.right - r.left < 16 || r.bottom - r.top < 16) continue;
            s = ScreenNew(r.left, r.top, r.right - r.left, r.bottom - r.top, 0, seed + i * 40503u, TubeFor(i, seed));
            if (!s) continue;
            g_s[g_ns++] = s;
            s->d.active = g_allMon || i == 0;
            if (s->d.active) { SetPool(&s->d, k, nActive); k++; DashStart(&s->d); }
        }
        if (!g_ns) return 1;
    }
    sdc = GetDC(NULL);
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_w;
    bi.bmiHeader.biHeight = -g_h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_bmp = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, (void **)&g_bits, NULL, 0);
    g_mem = CreateCompatibleDC(sdc);
    ReleaseDC(NULL, sdc);
    if (!g_bmp || !g_bits) return 1;
    SelectObject(g_mem, g_bmp);
    memset(g_bits, 0, (size_t)g_w * g_h * 4);
    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_last);
    g_start = GetTickCount();
    CheckNight();

    if (parent)
        hw = CreateWindowExA(0, wc.lpszClassName, "QTerm", WS_CHILD | WS_VISIBLE, 0, 0, g_w, g_h, parent, NULL, hi, NULL);
    else
        hw = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName, "QTerm", WS_POPUP | WS_VISIBLE,
                             vx, vy, g_w, g_h, NULL, NULL, hi, NULL);
    if (!hw) return 1;
    if (!parent) { SetForegroundWindow(hw); ShowCursor(FALSE); }
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (!parent) ShowCursor(TRUE);
    return 0;
}

static INT_PTR CALLBACK ConfigProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    switch (msg) {
    case WM_INITDIALOG: {
        static const char *ph[] = { "Green (P1)", "Amber (P3)", "White (P4)", "Alternate green / amber by monitor", "Random each time" };
        static const char *sp[] = { "Slow", "Normal", "Fast" };
        static const char *br[] = { "Full", "75%", "50%" };
        int i;
        for (i = 0; i < 5; i++) SendDlgItemMessageA(dlg, IDC_PHOS, CB_ADDSTRING, 0, (LPARAM)ph[i]);
        for (i = 0; i < 3; i++) SendDlgItemMessageA(dlg, IDC_SPEED, CB_ADDSTRING, 0, (LPARAM)sp[i]);
        for (i = 0; i < 3; i++) SendDlgItemMessageA(dlg, IDC_BRIGHT, CB_ADDSTRING, 0, (LPARAM)br[i]);
        SendDlgItemMessageA(dlg, IDC_PHOS, CB_SETCURSEL, g_phos, 0);
        SendDlgItemMessageA(dlg, IDC_SPEED, CB_SETCURSEL, g_speedIdx, 0);
        SendDlgItemMessageA(dlg, IDC_BRIGHT, CB_SETCURSEL, g_bright, 0);
        CheckDlgButton(dlg, IDC_GLOW, g_glow ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(dlg, IDC_SCAN, g_scan ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(dlg, IDC_NIGHT, g_night ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(dlg, IDC_ALLMON, g_allMon ? BST_CHECKED : BST_UNCHECKED);
        return TRUE; }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) {
            int p = (int)SendDlgItemMessageA(dlg, IDC_PHOS, CB_GETCURSEL, 0, 0);
            int s = (int)SendDlgItemMessageA(dlg, IDC_SPEED, CB_GETCURSEL, 0, 0);
            int b = (int)SendDlgItemMessageA(dlg, IDC_BRIGHT, CB_GETCURSEL, 0, 0);
            if (p >= 0 && p < 5) g_phos = p;
            if (s >= 0 && s < 3) g_speedIdx = s;
            if (b >= 0 && b < 3) g_bright = b;
            g_glow = IsDlgButtonChecked(dlg, IDC_GLOW) == BST_CHECKED;
            g_scan = IsDlgButtonChecked(dlg, IDC_SCAN) == BST_CHECKED;
            g_night = IsDlgButtonChecked(dlg, IDC_NIGHT) == BST_CHECKED;
            g_allMon = IsDlgButtonChecked(dlg, IDC_ALLMON) == BST_CHECKED;
            SaveSettings();
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == IDCANCEL) { EndDialog(dlg, IDCANCEL); return TRUE; }
        break;
    case WM_CLOSE:
        EndDialog(dlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show)
{
    char *p = cmd;
    char mode = 'c';
    HWND arg = NULL;
    (void)hp; (void)show;
    LoadSettings();
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '/' || *p == '-') {
        p++;
        mode = (char)(*p | 0x20);
        if (*p) p++;
        while (*p == ':' || *p == ' ' || *p == '\t') p++;
        if (*p >= '0' && *p <= '9') arg = (HWND)(UINT_PTR)_strtoui64(p, NULL, 10);
    }
    if (mode == 's') return RunSaver(hi, NULL);
    if (mode == 'p') {
        if (!arg || !IsWindow(arg)) return 0;
        g_preview = 1;
        return RunSaver(hi, arg);
    }
    DialogBoxParamA(hi, MAKEINTRESOURCEA(IDD_CONFIG), arg ? arg : GetForegroundWindow(), ConfigProc, 0);
    return 0;
}
#endif /* SHIM, WEBGDI, LINUXGDI */
