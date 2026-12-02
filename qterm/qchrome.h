/*
 * qchrome.h - QTerm's monochrome theme and its terminal-style "chrome": the panel frames,
 * header, ticker and the screens shown while a monitor reconfigures. These replace the
 * Ops Console versions in ops-console/layout.h (compiled out there when QRETRO is defined).
 * Everything here draws through softgdi.h into the Hercules-style frame buffer.
 */
#ifndef QCHROME_H
#define QCHROME_H

/* greys stand in for colours; softgdi.h turns them into off / dim / normal / bright */
static void RetroTheme(void)
{
    static const double tp[5] = { 0, 0.35, 0.65, 0.85, 1.0 };
    COLORREF tc[5];
    int i;
    TH.bg = RGB(0, 0, 0);
    TH.grid = RGB(52, 52, 52);
    TH.dim = RGB(105, 105, 105);
    TH.mid = RGB(175, 175, 175);
    TH.hi = RGB(232, 232, 232);
    TH.white = RGB(255, 255, 255);
    TH.alert = RGB(255, 255, 255);
    TH.accent = RGB(240, 240, 240);
    TH.panel = RGB(6, 6, 6);
    TH.faint = RGB(24, 24, 24);
    pFaint = CreatePen(PS_SOLID, 1, TH.faint);
    pGrid = CreatePen(PS_SOLID, 1, TH.grid);
    pDim = CreatePen(PS_SOLID, 1, TH.dim);
    pMid = CreatePen(PS_SOLID, 1, TH.mid);
    pHi = CreatePen(PS_SOLID, 1, TH.hi);
    pHi2 = CreatePen(PS_SOLID, 2, TH.hi);
    pGlow = CreatePen(PS_SOLID, 3, TH.bg);      /* the phosphor glow does this job now */
    pAlert = CreatePen(PS_SOLID, 1, TH.alert);
    pAlert2 = CreatePen(PS_SOLID, 2, TH.alert);
    bBg = CreateSolidBrush(TH.bg);
    bPanel = CreateSolidBrush(TH.panel);
    bDisk = CreateSolidBrush(RGB(26, 26, 26));
    bBldg = CreateSolidBrush(RGB(40, 40, 40));
    bGrid = CreateSolidBrush(TH.grid);
    bDim = CreateSolidBrush(TH.dim);
    bMid = CreateSolidBrush(TH.mid);
    bHi = CreateSolidBrush(TH.hi);
    bAlert = CreateSolidBrush(TH.alert);
    bAccent = CreateSolidBrush(TH.accent);
    for (i = 0; i < 16; i++) {
        COLORREF col = Mix(TH.bg, TH.hi, i / 15.0);
        pRamp[i] = CreatePen(PS_SOLID, 1, col);
        bRamp[i] = CreateSolidBrush(col);
    }
    for (i = 0; i < 256; i++) g_fpal[i] = ((DWORD)i << 16) | ((DWORD)i << 8) | (DWORD)i;
    /* darker than Ops Console's ramp, so a waterfall's noise floor stays mostly black */
    tc[0] = TH.bg; tc[1] = RGB(30, 30, 30); tc[2] = TH.dim; tc[3] = TH.mid; tc[4] = TH.white;
    BuildPal(g_tpal, tp, tc, 5);
}

/* double-line box, like the text-mode boxes of the period */
static void DblBox(HDC h, int l, int t, int r, int b, HPEN p)
{
    Frame(h, l, t, r, b, p);
    if (r - l > 6 && b - t > 6) Frame(h, l + 2, t + 2, r - 2, b - 2, p);
}

/* text in a gap cut out of a frame line: " TEXT " */
static void GapText(HDC h, Dash *d, int x, int y, COLORREF c, const char *s, int rev)
{
    int w = ((int)strlen(s) + 2) * d->cwS;
    Box(h, x, y - 1, x + w, y + d->lhS, rev ? bDim : bBg);
    T(h, x + d->cwS, y, rev ? TH.bg : c, "%s", s);
}

static int IsBiggestSlot(Dash *d, RECT rr)
{
    int i;
    long a = (long)(rr.right - rr.left) * (rr.bottom - rr.top), best = 0;
    for (i = 0; i < d->ns; i++) {
        long b = (long)(d->slot[i].r.right - d->slot[i].r.left) * (d->slot[i].r.bottom - d->slot[i].r.top);
        if (b > best) best = b;
    }
    return d->ns > 1 && a >= best;
}

/* a panel: double-line frame, title set into the top line (reverse video on the main panel) */
static RECT Panel(HDC h, Dash *d, RECT rr, const char *title, const char *tag)
{
    RECT in;
    int x = rr.left, y = rr.top, w = rr.right - rr.left, hh = rr.bottom - rr.top;
    int ty = y, fy = y + d->lhS / 2 - 1, maxc = w / d->cwS - 4;
    char t[64];
    Box(h, x, y, x + w, y + hh, bPanel);
    DblBox(h, x, fy, x + w, y + hh, pDim);
    _snprintf(t, sizeof t, "%.*s", maxc > 0 ? IMIN(maxc, 60) : 0, title);
    t[sizeof t - 1] = 0;
    if (t[0]) GapText(h, d, x + d->cwS * 2, ty, TH.hi, t, IsBiggestSlot(d, rr));
    if (tag && w > d->cwS * ((int)strlen(t) + (int)strlen(tag) + 9))
        GapText(h, d, x + w - d->cwS * ((int)strlen(tag) + 4), ty, TH.dim, tag, 0);
    in.left = x + 6; in.top = y + d->lhS + 4; in.right = x + w - 6; in.bottom = y + hh - 5;
    return in;
}

/* opening / closing: the frame is "typed" in - top line first, then the sides grow down */
static void Collapsed(HDC h, Dash *d, RECT r, double e, const char *msg)
{
    int w = r.right - r.left, hh = r.bottom - r.top, x = r.left, y = r.top;
    double ew = Smooth(e / 0.4), eh = Smooth((e - 0.3) / 0.7);
    int cw = IMAX(d->cwS, (int)(w * ew)), ch = (int)((hh - d->lhS / 2) * eh);
    int fy = y + d->lhS / 2 - 1;
    if (e <= 0.001) return;
    Box(h, x, y, x + w, y + hh, bPanel);
    SelectObject(h, pDim);
    Line(h, x, fy, x + cw, fy);
    Line(h, x, fy + 2, x + cw, fy + 2);
    if (ch > 2) {
        Line(h, x, fy, x, fy + ch); Line(h, x + 2, fy + 2, x + 2, fy + ch);
        Line(h, x + w - 1, fy, x + w - 1, fy + ch); Line(h, x + w - 3, fy + 2, x + w - 3, fy + ch);
    }
    if (eh < 0.999) Box(h, x + cw - (eh > 0 ? 0 : d->cwS), fy - d->lhS / 2 + 1, x + cw + (eh > 0 ? 0 : 1), fy + d->lhS / 2, fmod(d->t, 0.5) < 0.3 ? bHi : bPanel);
    if (msg && ch > d->lhS * 3 && w > d->cwS * ((int)strlen(msg) + 6)) {
        int tx = x + d->cwS * 2, ty = fy + d->lhS * 2;
        T(h, tx, ty, TH.mid, "%s", msg);
        if (fmod(d->t, 0.5) < 0.3) Box(h, tx + d->cwS * ((int)strlen(msg) + 1), ty, tx + d->cwS * ((int)strlen(msg) + 2), ty + d->lhS - 1, bMid);
    }
}

/* header: a double-line box with the station name in big letters, details and the clock */
static void DrawHeader(HDC h, Dash *d, int x, int y, int w, int hh, int m)
{
    SYSTEMTIME st;
    char b[96];
    int stn = d->hdrStation, tw, ctw, cy = y + hh / 2;
    static const char *sub[3] = { "SECTOR 7-G  NODE %s-%02d  CLEARANCE 5",
                                  "LAB 4  ARCHIVE %s-%02d  CONTAINMENT NOMINAL",
                                  "CORE %s-%02d  FIELD 99.97%%  TIER 3" };
    Box(h, x, y, x + w, y + hh, bPanel);
    DblBox(h, x + 1, y + 1, x + w - 1, y + hh - 1, pDim);
    GetSystemTime(&st);
    _snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02dZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    b[95] = 0;
    SelectObject(h, d->fL);
    tw = TW(h, STATION_TITLE[stn]);
    SelectObject(h, d->fM);
    ctw = TW(h, b);
    if (tw + ctw + m * 4 < w) {
        SelectObject(h, d->fL);
        T(h, x + m + 2, cy - d->lhL / 2 + 1, TH.hi, "%s", STATION_TITLE[stn]);
    } else {
        SelectObject(h, d->fM);
        tw = TW(h, STATION_TITLE[stn]);
        T(h, x + m + 2, cy - d->lhM / 2 + 1, TH.hi, "%s", STATION_TITLE[stn]);
    }
    SelectObject(h, d->fM);
    if (tw + ctw + m * 4 < w) TR(h, x + w - m - 2, cy - d->lhM / 2 + 1, TH.mid, b);
    SelectObject(h, d->fS);
    {
        char s[96];
        int sx = x + m * 2 + tw + d->cwS * 2, room = w - tw - ctw - m * 6 - d->cwS * 4;
        _snprintf(s, sizeof s, sub[stn], CODES[d->hdrCode], d->hdrNode);
        s[95] = 0;
        if (room > TW(h, s)) {
            T(h, sx, cy - d->lhS, TH.dim, "%s", s);
            T(h, sx, cy + 1, TH.dim, "(C)1987 SENTINEL SYSTEMS  ALL RIGHTS RESERVED");
        } else if (room > d->cwS * 12) {
            int on = fmod(d->t, 1.0) < 0.6;
            if (on) Box(h, sx, cy - d->lhS / 2, sx + d->cwS - 2, cy + d->lhS / 2 - 1, bHi);
            T(h, sx + d->cwS + 2, cy - d->lhS / 2, TH.dim, "ON-LINE");
        }
    }
}

/* ticker: one line of traffic under a double rule, like a terminal's status line */
static void DrawTicker(HDC h, Dash *d, int x, int y, int w, int hh, int m)
{
    int sd, wa, ty = y + (hh - d->lhS) / 2 + 1;
    Box(h, x, y, x + w, y + hh, bPanel);
    SelectObject(h, pDim);
    if (d->hdrPos == 0) { Line(h, x, y, x + w, y); Line(h, x, y + 2, x + w, y + 2); ty += 1; }
    else { Line(h, x, y + hh - 1, x + w, y + hh - 1); Line(h, x, y + hh - 3, x + w, y + hh - 3); ty -= 1; }
    SelectObject(h, d->fS);
    wa = TW(h, d->tkA);
    if (wa > 0 && d->tkX >= wa) {
        d->tkX -= wa;
        memcpy(d->tkA, d->tkB, sizeof d->tkA);
        GenTicker(d, d->tkB, sizeof d->tkB);
        wa = TW(h, d->tkA);
    }
    sd = SaveDC(h);
    IntersectClipRect(h, x + m, y, x + w - m, y + hh);
    /* whole-character steps, as a real terminal would scroll */
    {
        int off = ((int)d->tkX / d->cwS) * d->cwS;
        SetTextColor(h, TH.mid);
        TextOutA(h, x + m - off, ty, d->tkA, (int)strlen(d->tkA));
        TextOutA(h, x + m - off + wa, ty, d->tkB, (int)strlen(d->tkB));
    }
    RestoreDC(h, sd);
}

/* between layouts: a shell prompt types the reconfigure command */
static void RetroReconf(HDC h, Dash *d)
{
    char b[120];
    int n, x = d->rc.left + d->cwS * 2, y = d->rc.top + d->lhS * 2, total = 0;
    double t = d->phaseT;
    SelectObject(h, d->fS);
    _snprintf(b, sizeof b, "q@sentinel%d%% qmon -reconfigure -layout %d", d->hdrNode, d->layouts + 1);
    b[119] = 0;
    total = (int)strlen(b);
    n = (int)(t * 75);
    if (n > total) n = total;
    T(h, x, y, TH.mid, "%.*s", n, b);
    if (d->mini) return;
    if (t > 0.5) T(h, x, y + d->lhS, TH.dim, "qmon: releasing display matrix ... done");
    if (t > 0.6) T(h, x, y + d->lhS * 2, TH.dim, "qmon: allocating %d windows", 3 + d->layouts % 5);
    if (fmod(d->t, 0.5) < 0.3) {
        int cx = n < total ? x + n * d->cwS : x, cy = n < total ? y : y + d->lhS * (t > 0.6 ? 3 : t > 0.5 ? 2 : 1);
        Box(h, cx, cy, cx + d->cwS, cy + d->lhS - 1, bMid);
    }
}

#endif
