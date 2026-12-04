/*
 * Ops Console Screensaver
 * A "Hollywood command center" screensaver. Each monitor runs its own console of animated
 * panels (globe, city pursuit map, body scan, particle clouds, DNA, vitals, fingerprints,
 * accelerator ring, network graph, gauges, charts, logs...). Layouts rearrange every
 * 25-40 seconds and the whole display drifts slightly, so nothing stays put on screen.
 * Everything displayed is randomly generated and means nothing.
 *
 * Plain Win32 + GDI; runs on Windows XP / 7 and later.
 *   /s            run full screen
 *   /p <hwnd>     draw in the preview box of the Screen Saver Settings dialog
 *   /c[:<hwnd>]   settings dialog (also when run with no arguments)
 */
#include "common.h"
#include "mods_ops.h"
#include "mods_bio.h"
#include "mods_eng.h"
#include "mods_code.h"
#include "layout.h"

#if !defined(SHIM) && !defined(WEBGDI) && !defined(LINUXGDI)
#include "resource.h"

/* ------------------------------------------------------------------ settings */
static const char *REGKEY = "Software\\OpsConsoleScreensaver";

static void LoadSettings(void)
{
    HKEY k;
    DWORD v, sz;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, REGKEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        sz = sizeof v; if (RegQueryValueExA(k, "Theme", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS && v < 4) g_theme = (int)v;
        sz = sizeof v; if (RegQueryValueExA(k, "Speed", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS && v < 3) g_speedIdx = (int)v;
        sz = sizeof v; if (RegQueryValueExA(k, "AllMonitors", 0, 0, (BYTE *)&v, &sz) == ERROR_SUCCESS) g_allMon = v ? 1 : 0;
        RegCloseKey(k);
    }
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
}

static void SaveSettings(void)
{
    HKEY k;
    DWORD v;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, REGKEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) == ERROR_SUCCESS) {
        v = (DWORD)g_theme;    RegSetValueExA(k, "Theme", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_speedIdx; RegSetValueExA(k, "Speed", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        v = (DWORD)g_allMon;   RegSetValueExA(k, "AllMonitors", 0, REG_DWORD, (BYTE *)&v, sizeof v);
        RegCloseKey(k);
    }
}

/* ------------------------------------------------------------- window glue */
static Dash *g_d[MAXDASH];
static int g_nd;
static HDC g_mem;
static HBITMAP g_bmp;
static int g_w, g_h;
static int g_preview;
static POINT g_m0;
static int g_mInit;
static DWORD g_start;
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
    for (i = 0; i < g_nd; i++) {
        DashUpdate(g_d[i], dt);
        DashRender(g_mem, g_d[i]);
    }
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
    int vx, vy, i, nActive = 0, k;
    MonList ml;
    unsigned seed = GetTickCount() * 2654435761u;

    InitTheme();
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "OpsConsoleSaver";
    wc.hCursor = parent ? LoadCursor(NULL, IDC_ARROW) : NULL;
    RegisterClassA(&wc);

    sdc = GetDC(NULL);
    if (parent) {
        RECT pr;
        GetClientRect(parent, &pr);
        vx = vy = 0;
        g_w = IMAX(1, pr.right);
        g_h = IMAX(1, pr.bottom);
        g_nd = 1;
        g_d[0] = (Dash *)calloc(1, sizeof(Dash));
        DashInit(g_d[0], pr, 1, seed, sdc);
        SetPool(g_d[0], 0, 1);
        DashStart(g_d[0]);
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
        g_nd = ml.n;
        for (i = 0; i < ml.n; i++) if (g_allMon || i == 0) nActive++;
        for (i = 0, k = 0; i < ml.n; i++) {
            RECT r = ml.r[i];
            OffsetRect(&r, -vx, -vy);
            g_d[i] = (Dash *)calloc(1, sizeof(Dash));
            DashInit(g_d[i], r, 0, seed + i * 40503u, sdc);
            g_d[i]->active = g_allMon || i == 0;
            if (g_d[i]->active) { SetPool(g_d[i], k, nActive); k++; DashStart(g_d[i]); }
        }
    }
    g_mem = CreateCompatibleDC(sdc);
    g_bmp = CreateCompatibleBitmap(sdc, g_w, g_h);
    SelectObject(g_mem, g_bmp);
    ReleaseDC(NULL, sdc);
    {
        RECT all;
        SetRect(&all, 0, 0, g_w, g_h);
        FillRect(g_mem, &all, bBg);
    }
    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_last);
    g_start = GetTickCount();

    if (parent)
        hw = CreateWindowExA(0, wc.lpszClassName, "Ops Console", WS_CHILD | WS_VISIBLE, 0, 0, g_w, g_h, parent, NULL, hi, NULL);
    else
        hw = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName, "Ops Console", WS_POPUP | WS_VISIBLE,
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

/* ---------------------------------------------------------- settings dialog */
static INT_PTR CALLBACK ConfigProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    switch (msg) {
    case WM_INITDIALOG: {
        static const char *themes[] = { "Blue (classic)", "Green (terminal)", "Amber (vintage)", "Red (alert)" };
        static const char *speeds[] = { "Slow", "Normal", "Fast" };
        int i;
        for (i = 0; i < 4; i++) SendDlgItemMessageA(dlg, IDC_THEME, CB_ADDSTRING, 0, (LPARAM)themes[i]);
        for (i = 0; i < 3; i++) SendDlgItemMessageA(dlg, IDC_SPEED, CB_ADDSTRING, 0, (LPARAM)speeds[i]);
        SendDlgItemMessageA(dlg, IDC_THEME, CB_SETCURSEL, g_theme, 0);
        SendDlgItemMessageA(dlg, IDC_SPEED, CB_SETCURSEL, g_speedIdx, 0);
        CheckDlgButton(dlg, IDC_ALLMON, g_allMon ? BST_CHECKED : BST_UNCHECKED);
        return TRUE; }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) {
            int t = (int)SendDlgItemMessageA(dlg, IDC_THEME, CB_GETCURSEL, 0, 0);
            int s = (int)SendDlgItemMessageA(dlg, IDC_SPEED, CB_GETCURSEL, 0, 0);
            if (t >= 0 && t < 4) g_theme = t;
            if (s >= 0 && s < 3) g_speedIdx = s;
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

/* -------------------------------------------------------------------- main */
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
