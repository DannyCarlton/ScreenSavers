/* Ops Console Screensaver - shared definitions */
#ifndef OPS_COMMON_H
#define OPS_COMMON_H

#define WIN32_LEAN_AND_MEAN
#if defined(WEBGDI)
#include "gdiweb.h"   /* browser build: web/gdiweb.h */
#elif defined(LINUXGDI)
#include "gdilinux.h"  /* Linux build: linux/gdilinux.h */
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
#define ZMAX 10.0

/* ------------------------------------------------------------------ settings */
static int g_theme = 0, g_speedIdx = 1, g_allMon = 1;
static double g_speed = 1.0;

/* --------------------------------------------------------------------- theme */
typedef struct { COLORREF bg, panel, faint, grid, dim, mid, hi, white, alert, accent; } Theme;
static Theme TH;
static HPEN pFaint, pGrid, pDim, pMid, pHi, pHi2, pGlow, pAlert, pAlert2, pRamp[16];
static HBRUSH bBg, bPanel, bDisk, bBldg, bGrid, bDim, bMid, bHi, bAlert, bAccent, bRamp[16];
static DWORD g_fpal[256]; /* false-colour (thermal) palette, 0x00RRGGBB */
static DWORD g_tpal[256]; /* theme ramp palette, 0x00RRGGBB */

static COLORREF Mix(COLORREF a, COLORREF b, double t)
{
    t = CLAMP01(t);
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}

static DWORD Px(COLORREF c) { return ((DWORD)GetRValue(c) << 16) | ((DWORD)GetGValue(c) << 8) | (DWORD)GetBValue(c); }

static void BuildPal(DWORD *pal, const double *pos, const COLORREF *col, int n)
{
    int i, k;
    for (i = 0; i < 256; i++) {
        double v = i / 255.0;
        for (k = 0; k < n - 2 && v > pos[k + 1]; k++) {}
        pal[i] = Px(Mix(col[k], col[k + 1], (v - pos[k]) / (pos[k + 1] - pos[k])));
    }
}

static void InitTheme(void)
{
    /* bg, grid, dim, mid, hi, white, alert, accent */
    static const COLORREF T[4][8] = {
        { RGB(1,5,12),  RGB(0,32,64),  RGB(0,75,140), RGB(0,150,235), RGB(110,210,255), RGB(220,242,255), RGB(255,90,60),  RGB(190,235,60) },
        { RGB(1,8,3),   RGB(0,40,17),  RGB(0,95,42),  RGB(0,200,90),  RGB(90,255,150),  RGB(210,255,220), RGB(255,200,40), RGB(255,170,40) },
        { RGB(8,5,0),   RGB(46,26,0),  RGB(118,66,0), RGB(235,145,0), RGB(255,205,90),  RGB(255,238,200), RGB(255,70,40),  RGB(255,240,210) },
        { RGB(8,1,1),   RGB(44,7,7),   RGB(108,18,18),RGB(225,45,45), RGB(255,120,105), RGB(255,215,205), RGB(255,220,80), RGB(255,200,90) } };
    static const double fp[7] = { 0, 0.22, 0.42, 0.58, 0.74, 0.9, 1.0 };
    static const COLORREF fc[7] = { RGB(4,8,40), RGB(0,80,240), RGB(0,215,210), RGB(70,230,60), RGB(255,230,0), RGB(255,50,0), RGB(255,235,220) };
    const COLORREF *c = T[g_theme & 3];
    double tp[5] = { 0, 0.3, 0.6, 0.85, 1.0 };
    COLORREF tc[5];
    int i;
    TH.bg = c[0]; TH.grid = c[1]; TH.dim = c[2]; TH.mid = c[3]; TH.hi = c[4]; TH.white = c[5]; TH.alert = c[6]; TH.accent = c[7];
    TH.panel = Mix(c[0], c[1], 0.22);
    TH.faint = Mix(c[0], c[1], 0.38);
    pFaint = CreatePen(PS_SOLID, 1, TH.faint);
    pGrid = CreatePen(PS_SOLID, 1, TH.grid);
    pDim = CreatePen(PS_SOLID, 1, TH.dim);
    pMid = CreatePen(PS_SOLID, 1, TH.mid);
    pHi = CreatePen(PS_SOLID, 1, TH.hi);
    pHi2 = CreatePen(PS_SOLID, 2, TH.hi);
    pGlow = CreatePen(PS_SOLID, 3, Mix(TH.bg, TH.dim, 0.85));
    pAlert = CreatePen(PS_SOLID, 1, TH.alert);
    pAlert2 = CreatePen(PS_SOLID, 2, TH.alert);
    bBg = CreateSolidBrush(TH.bg);
    bPanel = CreateSolidBrush(TH.panel);
    bDisk = CreateSolidBrush(Mix(TH.bg, TH.grid, 0.45));
    bBldg = CreateSolidBrush(Mix(TH.bg, TH.grid, 0.7));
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
    BuildPal(g_fpal, fp, fc, 7);
    tc[0] = TH.panel; tc[1] = TH.dim; tc[2] = TH.mid; tc[3] = TH.hi; tc[4] = TH.white;
    BuildPal(g_tpal, tp, tc, 5);
}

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
static double Gauss(unsigned *s) { double u = Rf(s) + 1e-9, v = Rf(s); return sqrt(-2 * log(u)) * cos(2 * PI * v); }
static unsigned Hash3(int a, int b, unsigned s)
{
    unsigned h = (unsigned)a * 73856093u ^ (unsigned)b * 19349663u ^ s * 83492791u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

/* -------------------------------------------------------------- draw helpers */
static void T(HDC h, int x, int y, COLORREF c, const char *fmt, ...)
{
    char b[256];
    int n;
    va_list a;
    va_start(a, fmt);
    n = _vsnprintf(b, sizeof b - 1, fmt, a);
    va_end(a);
    b[sizeof b - 1] = 0;
    if (n < 0 || n > (int)sizeof b - 1) n = (int)strlen(b);
    SetTextColor(h, c);
    TextOutA(h, x, y, b, n);
}

static int TW(HDC h, const char *s)
{
    SIZE sz;
    GetTextExtentPoint32A(h, s, (int)strlen(s), &sz);
    return sz.cx;
}

static void TR(HDC h, int xr, int y, COLORREF c, const char *s)
{
    SetTextColor(h, c);
    TextOutA(h, xr - TW(h, s), y, s, (int)strlen(s));
}

static void TC(HDC h, int xc, int y, COLORREF c, const char *s)
{
    SetTextColor(h, c);
    TextOutA(h, xc - TW(h, s) / 2, y, s, (int)strlen(s));
}

static void Line(HDC h, int x1, int y1, int x2, int y2)
{
    MoveToEx(h, x1, y1, NULL);
    LineTo(h, x2, y2);
}

static void Box(HDC h, int l, int t, int r, int b, HBRUSH br)
{
    RECT rc;
    rc.left = l; rc.top = t; rc.right = r; rc.bottom = b;
    FillRect(h, &rc, br);
}

static void Frame(HDC h, int l, int t, int r, int b, HPEN p)
{
    SelectObject(h, GetStockObject(NULL_BRUSH));
    SelectObject(h, p);
    Rectangle(h, l, t, r, b);
}

static void Circle(HDC h, int cx, int cy, int r, HPEN p, HBRUSH b)
{
    SelectObject(h, p ? (HGDIOBJ)p : GetStockObject(NULL_PEN));
    SelectObject(h, b ? (HGDIOBJ)b : GetStockObject(NULL_BRUSH));
    Ellipse(h, cx - r, cy - r, cx + r + 1, cy + r + 1);
}

/* arc in degrees, 0 = up, clockwise */
static void ArcLine(HDC h, double cx, double cy, double r, double a0, double a1)
{
    POINT pts[200];
    int n = (int)(fabs(a1 - a0) / 3) + 2, i;
    if (n > 200) n = 200;
    for (i = 0; i < n; i++) {
        double a = (a0 + (a1 - a0) * i / (n - 1)) * D2R;
        pts[i].x = (LONG)(cx + sin(a) * r);
        pts[i].y = (LONG)(cy - cos(a) * r);
    }
    Polyline(h, pts, n);
}

static double Smooth(double x)
{
    x = CLAMP01(x);
    return x * x * (3 - 2 * x);
}

static double WrapDeg(double a)
{
    while (a > 180) a -= 360;
    while (a < -180) a += 360;
    return a;
}

static HFONT MkFont(int h, int bold)
{
    return CreateFontA(-h, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
}

static void Measure(HDC h, HFONT f, int *cw, int *lh)
{
    TEXTMETRICA tm;
    HGDIOBJ o = SelectObject(h, f);
    GetTextMetricsA(h, &tm);
    *cw = tm.tmAveCharWidth > 0 ? tm.tmAveCharWidth : 6;
    *lh = tm.tmHeight > 0 ? tm.tmHeight : 10;
    SelectObject(h, o);
}

/* stretch a 32bpp 0x00RRGGBB buffer onto the DC */
static void Blit(HDC h, const DWORD *buf, int bw, int bh, int x, int y, int w, int hh)
{
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = bw;
    bi.bmiHeader.biHeight = -bh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(h, HALFTONE);
    SetBrushOrgEx(h, 0, 0, NULL);
    StretchDIBits(h, x, y, w, hh, 0, 0, bw, bh, buf, &bi, DIB_RGB_COLORS, SRCCOPY);
}

/* ------------------------------------------------------------------ word lists */
static const char *CODES[] = { "ORION","KESTREL","BASILISK","NIMBUS","HALCYON","TALON","CERBERUS","AURORA",
    "VECTOR","MERIDIAN","OBSIDIAN","SENTINEL","ZENITH","PALADIN","CASCADE","TEMPEST","GRANITE","LANTERN","SABLE","WRAITH" };
#define NCODES ((int)(sizeof CODES / sizeof *CODES))
static const char *TASKS[] = { "DECRYPTING PAYLOAD","BYPASSING FIREWALL","TRIANGULATING SIGNAL","COMPILING HEURISTICS",
    "UPLOADING VECTORS","INDEXING ARCHIVE","REROUTING UPLINK","CRACKING CIPHER KEY","MAPPING SUBNET","SYNCING SATELLITES",
    "ANALYZING VOICEPRINT","RECONSTRUCTING IMAGE","PARSING INTERCEPTS","ENHANCING RESOLUTION","SPOOFING HANDSHAKE",
    "CORRELATING METADATA" };
#define NTASKS ((int)(sizeof TASKS / sizeof *TASKS))

/* ------------------------------------------------------------------- modules */
enum {
    /* station 0: operations */
    M_GLOBE, M_CITY, M_RADAR, M_LOG, M_MATRIX, M_PROG, M_BARS, M_TRACE, M_THERMAL, M_ORBIT, M_STORM,
    M_ASM, M_JS, M_COBOL,
    /* station 1: lab / biometrics */
    M_CLOUD, M_DNA, M_ECG, M_PRINT, M_TABLE, M_SPECTRO, M_MOLECULE, M_FORTRAN, M_LISP,
    /* station 2: engineering */
    M_RING, M_NET, M_DIALS, M_SLIDERS, M_CHART, M_WAVE, M_HEX, M_CRACK, M_SONAR, M_DAMAGE, M_SEISMO,
    M_PASCAL, M_DIFF,
    NMOD
};

/* which station (panel group) a panel belongs to: 0 operations, 1 lab, 2 engineering */
static int ModStation(int m) { return m < M_CLOUD ? 0 : m < M_RING ? 1 : 2; }

typedef struct {
    const char *title[3];
    int hero;          /* suits a big slot */
    int minW, minH;    /* in small-font character cells / lines */
    double amin, amax; /* acceptable width/height ratio */
} ModInfo;

static const ModInfo MI[NMOD] = {
    { { "GEOSPATIAL TRACKING", "ORBITAL SURVEILLANCE", "GLOBAL UPLINK MAP" },        1, 34, 18, 0.7, 2.8 },
    { { "URBAN GRID OVERLAY", "PURSUIT VECTOR", "SECTOR MAP // LIVE" },              1, 34, 14, 0.5, 4.5 },
    { { "PROXIMITY SCAN", "DOPPLER ARRAY", "PERIMETER SWEEP" },                      0, 22, 12, 0.6, 2.4 },
    { { "SYS.LOG", "KERNEL TRACE", "EVENT STREAM" },                                 0, 30, 6, 0.25, 9 },
    { { "NODE STATUS", "CELL ARRAY", "SENSOR GRID" },                                0, 16, 6, 0.3, 7 },
    { { "ACTIVE OPERATIONS", "TASK QUEUE", "BACKGROUND JOBS" },                      0, 28, 7, 0.5, 9 },
    { { "THROUGHPUT", "LOAD DISTRIBUTION", "CHANNEL POWER" },                        0, 22, 7, 0.6, 9 },
    { { "CALL TRACE", "SIGNAL TRIANGULATION", "INTERCEPT LOCK" },                    1, 34, 14, 0.7, 3.2 },
    { { "THERMAL OVERLAY", "STRUCTURE SCAN // IR", "FLOOR PLAN // HEAT" },           1, 34, 14, 0.8, 3.6 },
    { { "GROUND TRACK", "FLIGHT DYNAMICS", "ORBITAL TRAJECTORY" },                   1, 40, 14, 1.3, 4.5 },
    { { "DOPPLER WEATHER", "SEVERE CELL TRACKING", "STORM RADAR" },                  1, 26, 14, 0.6, 2.5 },
    { { "TARGETING SUBROUTINE", "FIRMWARE TRACE", "MACHINE CODE MONITOR" },          0, 40, 10, 0.6, 9 },
    { { "TELEMETRY CLIENT", "UPLINK SCRIPT", "FEED AGGREGATOR" },                    0, 36, 10, 0.5, 9 },
    { { "LEDGER BATCH RUN", "MAINFRAME JOB", "RECORDS PROCESSING" },                 0, 44, 12, 0.6, 9 },
    { { "PARTICLE CLUSTER ANALYSIS", "MOLECULAR DISPERSION", "SAMPLE TOPOGRAPHY" },  1, 26, 12, 0.6, 3 },
    { { "GENOME SEQUENCER", "DNA STRAND ANALYSIS", "HELIX RECONSTRUCTION" },         0, 22, 10, 0.25, 7 },
    { { "BIOMETRIC TELEMETRY", "VITAL SIGNS", "SUBJECT MONITOR" },                   0, 40, 10, 1.2, 9 },
    { { "IDENTITY MATCH", "LATENT PRINT ANALYSIS", "BIOMETRIC ID" },                 0, 30, 13, 0.6, 3.5 },
    { { "DATA EXTRACTION", "RECORD QUERY", "SUBJECT INDEX" },                        0, 38, 8, 0.6, 9 },
    { { "SPECTRAL WATERFALL", "RF SPECTRUM", "HARMONIC ANALYSIS" },                  0, 30, 9, 0.7, 9 },
    { { "MOLECULAR MODEL", "PROTEIN FOLD ANALYSIS", "COMPOUND STRUCTURE" },          1, 26, 12, 0.6, 3 },
    { { "TRAJECTORY SOLVER", "NUMERICAL KERNEL", "SIMULATION DECK" },                0, 40, 10, 0.6, 9 },
    { { "INFERENCE ENGINE", "SYMBOLIC REASONER", "LISP LISTENER" },                  0, 36, 9, 0.5, 9 },
    { { "ACCELERATOR RING", "PARTICLE COLLIDER", "BEAM CONTAINMENT" },               1, 34, 13, 0.9, 4 },
    { { "NETWORK TOPOLOGY", "NODE MESH", "LINK ANALYSIS" },                          1, 28, 12, 0.6, 3.2 },
    { { "CORE PARAMETERS", "CONTAINMENT FIELDS", "REACTOR STATUS" },                 0, 26, 10, 0.5, 9 },
    { { "CALIBRATION CONSOLE", "FIELD MODULATION", "TUNING MATRIX" },                0, 34, 7, 0.5, 7 },
    { { "TREND ANALYSIS", "ENERGY OUTPUT", "FLUX HISTORY" },                         0, 32, 8, 1.0, 9 },
    { { "SIGNAL ANALYSIS", "WAVEFORM CAPTURE", "CARRIER MONITOR" },                  0, 30, 7, 1.1, 10 },
    { { "MEMORY DUMP", "PACKET INSPECTOR", "BUFFER 0x7F" },                          0, 32, 6, 0.4, 9 },
    { { "CIPHER BREAK", "KEYSPACE SEARCH", "ACCESS CODE RECOVERY" },                 0, 34, 8, 1.2, 9 },
    { { "PASSIVE SONAR", "ACOUSTIC BEARING", "BROADBAND WATERFALL" },                1, 34, 12, 0.8, 4 },
    { { "DAMAGE CONTROL", "HULL INTEGRITY", "VESSEL SCHEMATIC" },                    0, 40, 10, 1.4, 6 },
    { { "SEISMIC ARRAY", "GROUND MOTION", "SEISMOGRAPH" },                           0, 34, 9, 1.0, 9 },
    { { "SOURCE EDITOR", "CONTROL PROGRAM", "GUIDANCE MODULE" },                     0, 44, 12, 0.6, 6 },
    { { "PATCH REVIEW", "FIRMWARE CHANGESET", "CODE REVIEW" },                       0, 44, 10, 0.6, 9 },
};

static const char *STATION_TITLE[3] = { "GLOBAL OPERATIONS GRID", "BIOMETRIC RESEARCH DIVISION", "ADVANCED SYSTEMS LABORATORY" };

/* ------------------------------------------------------------------ dashboard */
#define LOGN 64
#define HEXN 512
#define NODES 22
#define ARCS 12
#define BLIPS 7
#define BARS 24
#define PROGS 6
#define CELLS 1200
#define TRK 9
#define ECGN 480
#define SPW 112
#define SPH 72
#define CHN 160
#define CLN 360
#define CLK 6
#define TROWS 48
#define NDIAL 8
#define NSLD 24
#define NN 18
#define NE 30
#define RTN 24
#define MAXSLOT 8
#define NHEAT 6
#define MOLN 60
#define MOBB 40
#define SM_CH 4
#define SM_HZ 40
#define SMN 480

typedef struct { double x, y, wait, temp, px[5], py[5]; int room, np, ip; } Heat;

/* state for one code-scrolling panel (mods_code.h) */
enum { CP_ASM, CP_JS, CP_COBOL, CP_F77, CP_LISP, CP_PAS, CP_DIFF, NCODEP };
typedef struct {
    double t, pos, acc, hold;
    int src, line, chr, phase, n, sp, stk[8], reg[4];
    unsigned seed;
} CodeSt;

typedef struct {
    int mod, title;
    RECT r;
    double open, delay, age;
} Slot;

typedef struct {
    RECT rc;
    int mini, active, station, monIdx;
    HFONT fS, fM, fL;
    int cwS, lhS, cwM, lhM, cwL, lhL;
    double advS; /* exact advance of one small-font character (code panels line up columns with it) */
    HPEN pThG, pThM, pThA, pThH;
    unsigned rng;
    double t;
    int hdrCode, hdrNode;

    /* layout */
    int pool[NMOD], npool;
    Slot slot[MAXSLOT];
    int ns, tmpl, hdrPos, tkPos, hdrStation, phase, layouts;
    double phaseT, life, hdrOpen, tkOpen;
    double prevX[NMOD], prevY[NMOD];

    /* log */
    char logL[LOGN][112];
    unsigned char logC[LOGN];
    int logHead, logCount;
    double logAcc, logScroll, typeChars;
    /* hex */
    unsigned char hexB[HEXN], hexAge[HEXN];
    unsigned hexAddr;
    double hexShift;
    int hexBpr;
    /* globe */
    int gs;
    double gt, gdur, rotLon, tilt, zoom, fLon, fTilt, fZoom, tLat, tLon;
    char tName[40], tGrid[24];
    double nLat[NODES], nLon[NODES];
    int aA[ARCS], aB[ARCS];
    double aP[ARCS], aSpd[ARCS];
    double cPh[3][3], cOff[3][2];
    double trk[TRK][2];
    /* radar */
    double sweep;
    double bAng[BLIPS], bR[BLIPS], bI[BLIPS];
    int bId[BLIPS];
    /* bars */
    double bar[BARS], barT[BARS], barPk[BARS];
    /* progress */
    int pLbl[PROGS];
    double pVal[PROGS], pRate[PROGS], pHold[PROGS], pStall[PROGS];
    /* status matrix */
    unsigned char cell[CELLS];
    /* waveform */
    double wPh[4];
    /* ticker */
    char tkA[420], tkB[420];
    double tkX;
    /* city */
    double cvx, cvy, rt[RTN][2], rtP, rtLen, ux, uy, uHdg;
    int rtn, unitId;
    unsigned cSeed;
    /* subject number shown on the vitals panel */
    int brSubj;
    /* cloud */
    float clO[CLN][3];
    unsigned char clK[CLN];
    double clC0[CLK][3], clC1[CLK][3], clM, clRot, clNext;
    /* dna */
    double dnaPh, dnaScroll;
    char dnaSeq[128];
    double dnaMatch;
    /* ecg */
    float ecg[ECGN], ple[ECGN], rsp[ECGN];
    int ecgI;
    double ecgAcc, hrPh, rsPh, hr, hrT, spo2, temp, beat, bpS, bpD;
    /* print */
    double prT, prMx[8][2];
    unsigned prSeed;
    int prCand, prSubj;
    /* table */
    char tbId[TROWS][12];
    int tbName[TROWS], tbStat[TROWS], tbTop, tbHl;
    double tbA[TROWS], tbB[TROWS], tbSig[TROWS], tbScroll, tbHlT;
    /* spectro */
    unsigned char sp[SPH][SPW];
    float spNow[SPW];
    double spAcc, spPk[5], spPv[5];
    /* chart */
    float ch[3][CHN];
    int chHead;
    double chAcc;
    /* dials */
    double dv[NDIAL], dtg[NDIAL];
    /* sliders */
    double sv[NSLD], stg[NSLD];
    int sAct;
    double sActT;
    /* ring */
    double rgA1, rgA2, rgBurst, rgBa, rgE;
    int rgEv;
    unsigned rgSeed;
    /* net */
    double nx[NN], ny[NN], nvx[NN], nvy[NN];
    int ea[NE], eb[NE], nAlert;
    double ep[NE], es[NE], nT;
    /* call trace */
    double trT, trTw[9][2], trTx, trTy;
    int trDig[10], trOrd[10], trAct[3];
    unsigned trSeed;
    /* thermal floor plan */
    int thN[2], thFloor;
    double thX[2][7], thDoor[2][6];
    Heat th[NHEAT];
    unsigned thSeed;
    /* ground track */
    double obT, obPT, obInc[3], obPh[3], obLon0[3], obSpd[3];
    int obPoll;
    /* storm radar */
    double stCx[8], stCy[8], stA[8], stS[8], stVx, stVy, stSweep;
    int stId[8];
    /* molecule */
    float moP0[MOLN][3], moP1[MOLN][3];
    int moPar[MOLN], moSite[2];
    unsigned char moEl[MOLN];
    double moRot, moM, moNext, moE;
    /* code cracker */
    char ckCode[16];
    double ckLt[16], ckT;
    unsigned ckSeed;
    /* sonar */
    double soB0[6], soDr[6], soStart[6], soStr[6], soT, soNext;
    int soCls[6], soId[6], soSerial;
    /* damage control */
    unsigned char dmS[10], dmF[10];
    double dmT[10], dmNext;
    /* seismograph */
    float sm[SM_CH][SMN];
    int smI, smEv;
    double smAcc, smT, smNext, smMag, smDepth, smDist, smP[SM_CH], smS[SM_CH];
    /* code panels */
    CodeSt cd[NCODEP];
    char cbLog[8][80];
    int cbHead;
    double cbRead, cbRej, cbNext;
} Dash;

#endif
