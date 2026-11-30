/* QTerm - 1980s Unix-style workstation screensaver: shared definitions */
#ifndef QCOMMON_H
#define QCOMMON_H

#define WIN32_LEAN_AND_MEAN
#if defined(WEBGDI)
#include "gdiweb.h"   /* browser build: web/gdiweb.h */
#elif defined(SHIM)
#include "test/gdishim.h"
#else
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "coast.h"

#define PI 3.14159265358979323846
#define D2R (PI / 180.0)
#define IMIN(a, b) ((a) < (b) ? (a) : (b))
#define IMAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP01(v) ((v) < 0 ? 0 : ((v) > 1 ? 1 : (v)))
#define MAXDASH 8

/* ------------------------------------------------------------------ settings */
/* phosphor: 0 green, 1 amber, 2 alternate per monitor, 3 random each start */
static int g_phos = 0, g_speedIdx = 1, g_allMon = 1, g_scan = 1;
static double g_speed = 1.0;

/* ----------------------------------------------------------------------- rng */
static unsigned Rnd(unsigned *s)
{
    unsigned x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    if (!x) x = 0x9E3779B9u;
    return *s = x;
}
static double Rf(unsigned *s) { return (Rnd(s) & 0xFFFFFF) / (double)0x1000000; }
static int Ri(unsigned *s, int n) { return n > 0 ? (int)(Rnd(s) % (unsigned)n) : 0; }
static unsigned Hash3(int a, int b, unsigned s)
{
    unsigned h = (unsigned)a * 73856093u ^ (unsigned)b * 19349663u ^ s * 83492791u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}
static double Smooth(double x) { x = CLAMP01(x); return x * x * (3 - 2 * x); }

/* --------------------------------------------------------------- attributes */
enum { A_NORM, A_BRIGHT, A_DIM, A_REV, A_BLINK, A_REVDIM, A_HERC };

/* box drawing / block characters (WGL4, present in Lucida Console and Consolas) */
#define C_H 0x2500
#define C_V 0x2502
#define C_TL 0x250C
#define C_TR 0x2510
#define C_BL 0x2514
#define C_BR 0x2518
#define D_H 0x2550
#define D_V 0x2551
#define D_TL 0x2554
#define D_TR 0x2557
#define D_BL 0x255A
#define D_BR 0x255D
#define B_FULL 0x2588
#define B_DARK 0x2593
#define B_MED 0x2592
#define B_LITE 0x2591
#define B_UP 0x2580
#define B_LO 0x2584
#define B_SQ 0x25A0

/* ----------------------------------------------------------- 3x5 pixel font */
typedef struct { char c; const char *r[5]; } Glyph;
static const Glyph GLY[] = {
    {'A',{".#.","#.#","###","#.#","#.#"}},{'B',{"##.","#.#","##.","#.#","##."}},{'C',{".##","#..","#..","#..",".##"}},
    {'D',{"##.","#.#","#.#","#.#","##."}},{'E',{"###","#..","##.","#..","###"}},{'F',{"###","#..","##.","#..","#.."}},
    {'G',{".##","#..","#.#","#.#",".##"}},{'H',{"#.#","#.#","###","#.#","#.#"}},{'I',{"###",".#.",".#.",".#.","###"}},
    {'J',{"..#","..#","..#","#.#",".#."}},{'K',{"#.#","#.#","##.","#.#","#.#"}},{'L',{"#..","#..","#..","#..","###"}},
    {'M',{"#.#","###","###","#.#","#.#"}},{'N',{"##.","#.#","#.#","#.#","#.#"}},{'O',{".#.","#.#","#.#","#.#",".#."}},
    {'P',{"##.","#.#","##.","#..","#.."}},{'Q',{".#.","#.#","#.#","##.",".##"}},{'R',{"##.","#.#","##.","#.#","#.#"}},
    {'S',{".##","#..",".#.","..#","##."}},{'T',{"###",".#.",".#.",".#.",".#."}},{'U',{"#.#","#.#","#.#","#.#","###"}},
    {'V',{"#.#","#.#","#.#","#.#",".#."}},{'W',{"#.#","#.#","###","###","#.#"}},{'X',{"#.#","#.#",".#.","#.#","#.#"}},
    {'Y',{"#.#","#.#",".#.",".#.",".#."}},{'Z',{"###","..#",".#.","#..","###"}},{'0',{"###","#.#","#.#","#.#","###"}},
    {'1',{".#.","##.",".#.",".#.","###"}},{'2',{"##.","..#",".#.","#..","###"}},{'3',{"##.","..#",".#.","..#","##."}},
    {'4',{"#.#","#.#","###","..#","..#"}},{'5',{"###","#..","##.","..#","##."}},{'6',{".##","#..","###","#.#","###"}},
    {'7',{"###","..#",".#.",".#.",".#."}},{'8',{"###","#.#","###","#.#","###"}},{'9',{"###","#.#","###","..#","##."}},
    {'-',{"...","...","###","...","..."}},{'.',{"...","...","...","...",".#."}},{':',{"...",".#.","...",".#.","..."}},
    {'/',{"..#","..#",".#.","#..","#.."}},{'%',{"#.#","..#",".#.","#..","#.#"}},{' ',{"...","...","...","...","..."}},
};
static const Glyph *FindGlyph(char c)
{
    int i;
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (i = 0; i < (int)(sizeof GLY / sizeof *GLY); i++) if (GLY[i].c == c) return &GLY[i];
    return &GLY[sizeof GLY / sizeof *GLY - 1];
}

/* ------------------------------------------------------------------- modules */
enum {
    /* station 0: field operations */
    Q_SHELL, Q_MAP, Q_TELEX, Q_RADAR, Q_ACCESS, Q_CLOCK,
    /* station 1: technical branch */
    Q_GADGET, Q_SCOPE, Q_TELEM, Q_FREQ, Q_OCTAL, Q_PROJ,
    /* station 2: intelligence */
    Q_DOSSIER, Q_CIPHER, Q_GLOBE, Q_SAT, Q_TOP, Q_INTERCEPT,
    NQM
};

typedef struct {
    const char *title[3];
    int hero;
    int minW, minH;      /* cells, including the border */
    double amin, amax;   /* acceptable aspect, measured in pixels */
    int herc;            /* uses the Hercules graphics layer */
} QInfo;

static const QInfo QI[NQM] = {
    { { "sh - ttyp0", "csh - ttyp3", "ksh - console" },               1, 40, 10, 0.5, 9, 0 },
    { { "TRACK - world", "GLOBAL POSITION FIX", "SURVEILLANCE GRID" },  1, 44, 12, 1.4, 6, 0 },
    { { "telex - line 4", "TELEPRINTER", "INCOMING TRAFFIC" },          0, 36, 8, 0.5, 9, 0 },
    { { "sonar", "PROXIMITY RADAR", "PERIMETER SCAN" },                0, 24, 10, 0.5, 3.5, 0 },
    { { "login", "ACCESS CONTROL", "AUTH - remote" },                  0, 32, 9, 0.5, 9, 0 },
    { { "MISSION CLOCK", "COUNTDOWN", "OPERATION TIMER" },             0, 34, 9, 0.6, 9, 0 },
    { { "SCHEMATIC", "DEVICE WIREFRAME", "PROTOTYPE VIEWER" },         1, 36, 13, 0.6, 4.5, 1 },
    { { "VOICEPRINT", "AUDIO ANALYSIS", "OSCILLOSCOPE" },              0, 32, 9, 0.6, 9, 1 },
    { { "VEHICLE TELEMETRY", "PURSUIT CAR - LINK", "TELEMETRY" },      0, 40, 10, 0.6, 9, 0 },
    { { "RF SCANNER", "FREQUENCY SWEEP", "SIGNAL HUNTER" },            0, 30, 8, 0.5, 9, 0 },
    { { "od -o core", "MEMORY DUMP", "od - /dev/mem" },                0, 44, 8, 0.4, 9, 0 },
    { { "WORKSHOP QUEUE", "PROTOTYPE STATUS", "R&D PROJECTS" },        0, 44, 7, 0.6, 9, 0 },
    { { "DOSSIER", "PERSONNEL FILE", "SUBJECT RECORD" },               1, 46, 13, 0.8, 6, 0 },
    { { "crypt - decode", "CIPHER ANALYSIS", "DECRYPTION" },           0, 32, 8, 0.4, 9, 0 },
    { { "ORBITAL VIEW", "GLOBE - vector", "EARTH STATION" },           1, 24, 10, 0.5, 3.5, 1 },
    { { "SAT TRACK", "ORBIT PREDICTION", "UPLINK SCHEDULE" },          1, 38, 12, 0.6, 6, 0 },
    { { "top", "PROCESS MONITOR", "SYSTEM LOAD" },                     0, 46, 9, 0.5, 9, 0 },
    { { "INTERCEPT", "LINE TAP - 7", "TRANSCRIPT" },                   0, 30, 7, 0.3, 9, 0 },
};
static const char *QSTATION[3] = { "FIELD OPERATIONS", "TECHNICAL BRANCH", "INTELLIGENCE" };

static const char *BIRDS[] = { "NIGHTINGALE","KESTREL","MAGPIE","HERON","OSPREY","CORMORANT","PELICAN","SPARROWHAWK",
    "KINGFISHER","LAPWING","CURLEW","BITTERN","MERLIN","GOSHAWK","WAXWING","FIRECREST" };
#define NBIRDS ((int)(sizeof BIRDS / sizeof *BIRDS))
typedef struct { const char *name; double lat, lon; } City;
static const City CITIES[] = { {"LONDON",51.5,-0.1},{"MOSCOW",55.8,37.6},{"ZURICH",47.4,8.5},{"ISTANBUL",41.0,29.0},
    {"HONG KONG",22.3,114.2},{"HAVANA",23.1,-82.4},{"CAIRO",30.0,31.2},{"RIO",-22.9,-43.2},{"TOKYO",35.7,139.7},
    {"SYDNEY",-33.9,151.2},{"NEW YORK",40.7,-74.0},{"BERLIN",52.5,13.4},{"LISBON",38.7,-9.1},{"VENICE",45.4,12.3},
    {"MONACO",43.7,7.4},{"BANGKOK",13.8,100.5},{"NAIROBI",-1.3,36.8},{"REYKJAVIK",64.1,-21.9},{"MACAU",22.2,113.5},
    {"BUENOS AIRES",-34.6,-58.4},{"VIENNA",48.2,16.4},{"TANGIER",35.8,-5.8} };
#define NCITY ((int)(sizeof CITIES / sizeof *CITIES))

/* ------------------------------------------------------------------- tty */
#define TTYL 48
#define TTYW 160
typedef struct {
    char line[TTYL][TTYW];
    unsigned char lat[TTYL][TTYW];
    int head, count;
    char cur[TTYW];
    unsigned char cat[TTYW];
    int curLen, curAt;
    char q[4096];
    int qlen, qpos, fast;
    double acc, pause, cps;
} Tty;

/* ------------------------------------------------------------------ windows */
#define MAXWIN 8
#define MAXCOLS 260
#define MAXROWS 96
typedef struct { WCHAR ch; unsigned char at; } Cell;

typedef struct {
    int mod, title, dbl;
    int x, y, w, h;        /* cells, including border */
    int hx, hy, hw, hh;    /* graphics region in cells (hw == 0: none) */
    unsigned char *hb;     /* graphics buffer, intensity 0..255 */
    int hbw, hbh, hsx, hsy;
    double age;
} Win;

#define ECGN 400
typedef struct {
    RECT rc;
    int mini, active, station, monIdx;
    /* phosphor colours */
    COLORREF cBg, cDim, cNorm, cBright, cGlow;
    HBRUSH brBg, brDim, brNorm, brBright;
    HPEN pnScan, pnBeam;
    DWORD hpal[256];
    /* text grid */
    HFONT font;
    int cw, ch, cols, rows, ox, oy;
    Cell cell[MAXROWS][MAXCOLS];
    int clx, cly, clw, clh;  /* clip for Put */
    unsigned rng;
    double t, dt;
    /* layout */
    int pool[NQM], npool;
    Win win[MAXWIN];
    int nw, tmpl, barPos, phase, layouts, hdrStation;
    double phaseT, life, prevX[NQM], prevY[NQM];
    char host[24];

    /* module state */
    Tty sh, tx, ic;
    int mapW, mapH; unsigned char *mapMask; int mapFrom, mapTo, mapSubj; double mapP;
    double rdSweep, rdA[8], rdR[8], rdI[8]; int rdId[8];
    int acStage, acTries; double acT; char acGuess[16]; int acUser, acOk;
    double ckLeft; int ckOp; double ckWarn;
    int gdModel; double gdRot, gdT;
    double scPh[4]; float scTrace[ECGN]; int scI; double scAcc, scMatch;
    double tmSpeed, tmRpm, tmFuel, tmAlt, tmTemp, tmBoost, tmHist[128]; int tmHi; double tmAcc; int tmCm[4];
    double fqBars[64], fqPeak[64], fqScan; int fqLock; double fqLockT;
    unsigned char ocB[512], ocAge[512]; unsigned ocAddr; double ocShift;
    double pjVal[10], pjRate[10]; int pjName[10], pjStat[10];
    int dsSubj, dsCity, dsNat, dsAff, dsStat, dsAge; double dsT; unsigned dsSeed;
    char cpPlain[200], cpCiph[200]; int cpLen; double cpT, cpKey;
    double gbRot;
    double stA; int stSat; double stNext;
    double tpCpu[16], tpTime[16]; int tpPid[16], tpOrder[16]; double tpLoad[3], tpAcc;
} Q;

/* ------------------------------------------------------------ cell writing */
static void Put(Q *q, int x, int y, WCHAR c, int a)
{
    if (x < q->clx || y < q->cly || x >= q->clx + q->clw || y >= q->cly + q->clh) return;
    if (x < 0 || y < 0 || x >= q->cols || y >= q->rows) return;
    q->cell[y][x].ch = c;
    q->cell[y][x].at = (unsigned char)a;
}

static int PutS(Q *q, int x, int y, int a, const char *s)
{
    int n = 0;
    while (*s) { Put(q, x + n, y, (WCHAR)(unsigned char)*s, a); s++; n++; }
    return n;
}

static int PutF(Q *q, int x, int y, int a, const char *fmt, ...)
{
    char b[300];
    va_list v;
    va_start(v, fmt);
    _vsnprintf(b, sizeof b - 1, fmt, v);
    va_end(v);
    b[sizeof b - 1] = 0;
    return PutS(q, x, y, a, b);
}

static void Fill(Q *q, int x, int y, int w, WCHAR c, int a)
{
    int i;
    for (i = 0; i < w; i++) Put(q, x + i, y, c, a);
}

static void SetClip(Q *q, int x, int y, int w, int h) { q->clx = x; q->cly = y; q->clw = w; q->clh = h; }

/* big 3x5 banner text made of block characters; wide = 2 cells per pixel */
static int BannerW(const char *s, int wide) { return (int)strlen(s) * (wide ? 8 : 4) - (wide ? 2 : 1); }
static void Banner(Q *q, int x, int y, int a, const char *s, int wide)
{
    int k, r, c;
    for (k = 0; s[k]; k++) {
        const Glyph *g = FindGlyph(s[k]);
        for (r = 0; r < 5; r++)
            for (c = 0; c < 3; c++)
                if (g->r[r][c] == '#') {
                    if (wide) { Put(q, x + k * 8 + c * 2, y + r, B_FULL, a); Put(q, x + k * 8 + c * 2 + 1, y + r, B_FULL, a); }
                    else Put(q, x + k * 4 + c, y + r, B_FULL, a);
                }
    }
}

/* text progress bar [#####.....] */
static void Bar(Q *q, int x, int y, int w, double v, int a)
{
    int i, n = (int)(CLAMP01(v) * w + 0.5);
    for (i = 0; i < w; i++) Put(q, x + i, y, i < n ? B_FULL : B_LITE, i < n ? a : A_DIM);
}

/* -------------------------------------------------------- hercules buffer */
static void HPix(Win *w, int x, int y, int v)
{
    unsigned char *p;
    if (x < 0 || y < 0 || x >= w->hbw || y >= w->hbh) return;
    p = &w->hb[y * w->hbw + x];
    if (v > *p) *p = (unsigned char)v;
}

static void HLine(Win *w, int x0, int y0, int x1, int y1, int v)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, n = 0;
    for (;;) {
        HPix(w, x0, y0, v);
        if ((x0 == x1 && y0 == y1) || ++n > 4000) break;
        {
            int e2 = 2 * e;
            if (e2 >= dy) { e += dy; x0 += sx; }
            if (e2 <= dx) { e += dx; y0 += sy; }
        }
    }
}

static void HDotLine(Win *w, int x0, int y0, int x1, int y1, int v)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, n = 0;
    for (;;) {
        if (!(n & 1)) HPix(w, x0, y0, v);
        if ((x0 == x1 && y0 == y1) || ++n > 4000) break;
        {
            int e2 = 2 * e;
            if (e2 >= dy) { e += dy; x0 += sx; }
            if (e2 <= dx) { e += dx; y0 += sy; }
        }
    }
}

static void HText(Win *w, int x, int y, const char *s, int v)
{
    int k, r, c;
    for (k = 0; s[k]; k++) {
        const Glyph *g = FindGlyph(s[k]);
        for (r = 0; r < 5; r++)
            for (c = 0; c < 3; c++)
                if (g->r[r][c] == '#') HPix(w, x + k * 4 + c, y + r, v);
    }
}

static void HDecay(Win *w, double f)
{
    int i, n = w->hbw * w->hbh, k = (int)(f * 256);
    for (i = 0; i < n; i++) w->hb[i] = (unsigned char)((w->hb[i] * k) >> 8);
}

/* ---------------------------------------------------------------- phosphor */
static COLORREF Mix(COLORREF a, COLORREF b, double t)
{
    t = CLAMP01(t);
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}

static void SetPhosphor(Q *q, int amber)
{
    int i;
    if (amber) {
        q->cBg = RGB(10, 6, 0); q->cDim = RGB(135, 80, 0); q->cNorm = RGB(255, 168, 0); q->cBright = RGB(255, 222, 150); q->cGlow = RGB(70, 38, 0);
    } else {
        q->cBg = RGB(2, 11, 4); q->cDim = RGB(25, 115, 50); q->cNorm = RGB(55, 220, 100); q->cBright = RGB(180, 255, 190); q->cGlow = RGB(12, 60, 25);
    }
    q->brBg = CreateSolidBrush(q->cBg);
    q->brDim = CreateSolidBrush(q->cDim);
    q->brNorm = CreateSolidBrush(q->cNorm);
    q->brBright = CreateSolidBrush(q->cBright);
    q->pnScan = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    q->pnBeam = CreatePen(PS_SOLID, 2, q->cBright);
    for (i = 0; i < 256; i++) {
        double v = i / 255.0;
        COLORREF c = v < 0.5 ? Mix(q->cBg, q->cNorm, v * 2) : Mix(q->cNorm, q->cBright, (v - 0.5) * 2);
        q->hpal[i] = ((DWORD)GetRValue(c) << 16) | ((DWORD)GetGValue(c) << 8) | GetBValue(c);
    }
}

/* ------------------------------------------------------------------- tty */
static void TtyFeed(Tty *t, const char *fmt, ...)
{
    char b[1024];
    int n;
    va_list v;
    va_start(v, fmt);
    n = _vsnprintf(b, sizeof b - 1, fmt, v);
    va_end(v);
    b[sizeof b - 1] = 0;
    if (n < 0 || n > (int)sizeof b - 1) n = (int)strlen(b);
    if (t->qpos > 2048) { memmove(t->q, t->q + t->qpos, t->qlen - t->qpos); t->qlen -= t->qpos; t->qpos = 0; }
    if (t->qlen + n >= (int)sizeof t->q) return;
    memcpy(t->q + t->qlen, b, n);
    t->qlen += n;
}

static void TtyCommit(Tty *t)
{
    int i = t->head;
    memcpy(t->line[i], t->cur, t->curLen);
    memcpy(t->lat[i], t->cat, t->curLen);
    t->line[i][t->curLen] = 0;
    t->head = (t->head + 1) % TTYL;
    if (t->count < TTYL) t->count++;
    t->curLen = 0;
    t->curAt = A_NORM;
}

/* control codes: \1 slow typing, \2 fast output, \3 pause, \4 bright, \5 dim, \6 normal, \7 reverse */
static void TtyUpdate(Tty *t, double dt, unsigned *r)
{
    if (t->pause > 0) { t->pause -= dt; return; }
    t->acc += dt * (t->fast ? 700 : (t->cps > 0 ? t->cps : 11 + Rf(r) * 9));
    if (t->acc > 40) t->acc = 40;
    while (t->acc >= 1 && t->qpos < t->qlen) {
        char c = t->q[t->qpos++];
        t->acc -= 1;
        switch (c) {
        case '\n': TtyCommit(t); if (t->fast) t->acc -= 6; break;
        case 1: t->fast = 0; t->acc = 0; break;
        case 2: t->fast = 1; break;
        case 3: t->pause = 0.5 + Rf(r) * 0.9; t->acc = 0; return;
        case 4: t->curAt = A_BRIGHT; break;
        case 5: t->curAt = A_DIM; break;
        case 6: t->curAt = A_NORM; break;
        case 7: t->curAt = A_REV; break;
        default:
            if (t->curLen < TTYW - 1) { t->cur[t->curLen] = c; t->cat[t->curLen] = (unsigned char)t->curAt; t->curLen++; }
        }
    }
}

static int TtyIdle(Tty *t) { return t->qpos >= t->qlen && t->pause <= 0; }

static void TtyDraw(Q *q, Tty *t, int x, int y, int w, int h, int cursor)
{
    int r, k, row = y + h - 1;
    for (k = 0; k < t->curLen && k < w; k++) Put(q, x + k, row, (WCHAR)(unsigned char)t->cur[k], t->cat[k]);
    if (cursor && fmod(q->t, 0.8) < 0.45) Put(q, x + IMIN(t->curLen, w - 1), row, B_FULL, A_NORM);
    for (r = 1; r < h && r <= t->count; r++) {
        int idx = (t->head - r + TTYL * 2) % TTYL;
        const char *s = t->line[idx];
        for (k = 0; s[k] && k < w; k++) Put(q, x + k, row - r, (WCHAR)(unsigned char)s[k], t->lat[idx][k]);
    }
}

#endif
