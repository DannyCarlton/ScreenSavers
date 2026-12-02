/*
 * softgdi.h - a small software version of the Win32 GDI calls the Ops Console panels use.
 *
 * QTerm draws the Ops Console panels into a low-resolution "Hercules" frame buffer instead of
 * the real screen. Every GDI call the panel code makes (lines, polygons, ellipses, fills, text,
 * StretchDIBits, clipping, SaveDC/RestoreDC) is redirected here by the #defines at the bottom,
 * so the panel source stays exactly as it is in ops-console/.
 *
 * The buffer holds one byte per pixel: the phosphor drive level. Colours are reduced to grey
 * and then to the few levels a monochrome adapter could show (off, dim, normal, bright); greys
 * darker than "dim" are ordered-dithered, the way Hercules software faked shades. Text is never
 * dithered, and is drawn with the IBM-style 8x8 font in font8x8.h.
 *
 * Include this after <windows.h> (or web/gdiweb.h) and before ops-console/common.h.
 */
#ifndef SOFTGDI_H
#define SOFTGDI_H

#include "font8x8.h"

#ifndef BLACK_BRUSH
#define BLACK_BRUSH 4
#endif
#ifndef WHITE_PEN
#define WHITE_PEN 6
#endif
#ifndef BLACK_PEN
#define BLACK_PEN 7
#endif

/* phosphor drive levels written into the buffer */
#define LV_DIM 120
#define LV_NORM 190
#define LV_BRIGHT 255

enum { SG_PEN = 1, SG_BRUSH, SG_FONT };
typedef struct { int kind, width, grey, nul, font; } SgObj;

/* fonts: 0 small 8x8, 1 medium 8x16 (tall), 2 large 16x16 */
static const int SG_FCW[3] = { 8, 8, 16 }, SG_FLH[3] = { 9, 17, 18 }, SG_FSX[3] = { 1, 1, 2 }, SG_FSY[3] = { 1, 2, 2 };

typedef struct { SgObj *pen, *brush, *font; int tgrey; RECT clip; } SgState;

typedef struct {
    unsigned char *px;      /* w * h drive levels */
    int w, h;
    SgObj *pen, *brush, *font;
    int tgrey, curX, curY, stretchMode;
    RECT clip;              /* always inside the buffer */
    SgState stk[48];
    int sp;
} SgDC;

static SgObj sg_nullPen = { SG_PEN, 0, 0, 1, 0 }, sg_nullBrush = { SG_BRUSH, 0, 0, 1, 0 };
static SgObj sg_blackBrush = { SG_BRUSH, 0, 0, 0, 0 }, sg_whiteBrush = { SG_BRUSH, 0, 255, 0, 0 };
static SgObj sg_whitePen = { SG_PEN, 1, 255, 0, 0 }, sg_blackPen = { SG_PEN, 1, 0, 0, 0 };
static SgObj sg_sysFont = { SG_FONT, 0, 0, 0, 0 };
static int sg_fontSeq;

static const unsigned char SG_BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

static int sg_grey(COLORREF c)
{
    int r = GetRValue(c), g = GetGValue(c), b = GetBValue(c), m = r > g ? r : g;
    return m > b ? m : b;
}

/* grey -> drive level for graphics (dark greys are dithered) */
static int sg_lv(int g, int x, int y)
{
    if (g < 14) return 0;
    if (g < 84) return (g - 14) * 16 / 70 > SG_BAYER[y & 3][x & 3] ? LV_DIM : 0;
    if (g < 150) return LV_DIM;
    if (g < 215) return LV_NORM;
    return LV_BRIGHT;
}

/* grey -> drive level for text (never dithered) */
static int sg_tlv(int g)
{
    if (g < 30) return 0;
    if (g < 150) return LV_DIM;
    if (g < 215) return LV_NORM;
    return LV_BRIGHT;
}

static SgDC *SGD(HDC h) { return (SgDC *)(void *)h; }

static void sg_Init(SgDC *d, unsigned char *px, int w, int h)
{
    memset(d, 0, sizeof *d);
    d->px = px; d->w = w; d->h = h;
    d->pen = &sg_whitePen; d->brush = &sg_whiteBrush; d->font = &sg_sysFont;
    d->tgrey = 255;
    d->clip.left = 0; d->clip.top = 0; d->clip.right = w; d->clip.bottom = h;
}

static void sg_ResetClip(SgDC *d)
{
    d->clip.left = 0; d->clip.top = 0; d->clip.right = d->w; d->clip.bottom = d->h;
    d->sp = 0;
}

static void sg_Clear(SgDC *d) { memset(d->px, 0, (size_t)d->w * d->h); }

/* ------------------------------------------------------------- primitives */
static void sg_span(SgDC *d, int x0, int x1, int y, int grey) /* x0..x1 inclusive */
{
    unsigned char *p;
    int x;
    if (y < d->clip.top || y >= d->clip.bottom) return;
    if (x0 > x1) { x = x0; x0 = x1; x1 = x; }
    if (x0 < d->clip.left) x0 = d->clip.left;
    if (x1 >= d->clip.right) x1 = d->clip.right - 1;
    if (x0 > x1) return;
    p = d->px + (size_t)y * d->w;
    if (grey >= 84 || grey < 14) { int v = sg_lv(grey, 0, 0); memset(p + x0, v, (size_t)(x1 - x0 + 1)); return; }
    for (x = x0; x <= x1; x++) p[x] = (unsigned char)sg_lv(grey, x, y);
}

static void sg_pix(SgDC *d, int x, int y, int grey)
{
    if (x < d->clip.left || y < d->clip.top || x >= d->clip.right || y >= d->clip.bottom) return;
    d->px[(size_t)y * d->w + x] = (unsigned char)sg_lv(grey, x, y);
}

/* pen dot: 1 pixel, or a small square / round blob for wide pens */
static void sg_dot(SgDC *d, int x, int y, SgObj *pen)
{
    int w = pen->width < 1 ? 1 : pen->width, r, k;
    if (w == 1) { sg_pix(d, x, y, pen->grey); return; }
    r = w / 2;
    for (k = -r; k < w - r; k++) {
        int ex = (w >= 4 && (k == -r || k == w - r - 1)) ? 1 : 0; /* round the corners of thick pens */
        sg_span(d, x - r + ex, x + w - r - 1 - ex, y + k, pen->grey);
    }
}

/* Bresenham line; the last point is not drawn, as in GDI */
static void sg_line(SgDC *d, int x0, int y0, int x1, int y1, SgObj *pen, int last)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, n = 0;
    if (!pen || pen->nul) return;
    /* skip lines that are far outside the clip (with room for the pen width) */
    {
        int m = pen->width + 2;
        if ((x0 < d->clip.left - m && x1 < d->clip.left - m) || (x0 >= d->clip.right + m && x1 >= d->clip.right + m) ||
            (y0 < d->clip.top - m && y1 < d->clip.top - m) || (y0 >= d->clip.bottom + m && y1 >= d->clip.bottom + m)) return;
    }
    if (dx > 20000 || -dy > 20000) return;
    for (;;) {
        if (x0 == x1 && y0 == y1) { if (last) sg_dot(d, x0, y0, pen); break; }
        sg_dot(d, x0, y0, pen);
        if (++n > 40000) break;
        {
            int e2 = 2 * e;
            if (e2 >= dy) { e += dy; x0 += sx; }
            if (e2 <= dx) { e += dx; y0 += sy; }
        }
    }
}

static void sg_fillRect(SgDC *d, int l, int t, int r, int b, int grey)
{
    int y;
    if (t < d->clip.top) t = d->clip.top;
    if (b > d->clip.bottom) b = d->clip.bottom;
    for (y = t; y < b; y++) sg_span(d, l, r - 1, y, grey);
}

/* ------------------------------------------------------------ GDI subset */
static HPEN sg_CreatePen(int style, int width, COLORREF c)
{
    SgObj *o = (SgObj *)calloc(1, sizeof(SgObj));
    (void)style;
    if (!o) return (HPEN)(void *)&sg_whitePen;
    o->kind = SG_PEN; o->width = width < 1 ? 1 : width; o->grey = sg_grey(c);
    return (HPEN)(void *)o;
}

static HBRUSH sg_CreateSolidBrush(COLORREF c)
{
    SgObj *o = (SgObj *)calloc(1, sizeof(SgObj));
    if (!o) return (HBRUSH)(void *)&sg_whiteBrush;
    o->kind = SG_BRUSH; o->grey = sg_grey(c);
    return (HBRUSH)(void *)o;
}

/* The panels create their small, medium and large fonts in that order (DashInit, MkFont),
   so fonts are handed out in turn: small 8x8, medium 8x16, large 16x16. */
static HFONT sg_CreateFontA(int h, int a, int b, int c, int wt, DWORD i, DWORD u, DWORD s, DWORD cs, DWORD op, DWORD cp, DWORD q, DWORD pf, const char *face)
{
    SgObj *o = (SgObj *)calloc(1, sizeof(SgObj));
    (void)h; (void)a; (void)b; (void)c; (void)wt; (void)i; (void)u; (void)s; (void)cs; (void)op; (void)cp; (void)q; (void)pf; (void)face;
    if (!o) return (HFONT)(void *)&sg_sysFont;
    o->kind = SG_FONT; o->font = sg_fontSeq++ % 3;
    return (HFONT)(void *)o;
}

static HGDIOBJ sg_GetStockObject(int which)
{
    switch (which) {
    case NULL_PEN: return (HGDIOBJ)&sg_nullPen;
    case NULL_BRUSH: return (HGDIOBJ)&sg_nullBrush;
    case BLACK_BRUSH: return (HGDIOBJ)&sg_blackBrush;
    case WHITE_PEN: return (HGDIOBJ)&sg_whitePen;
    case BLACK_PEN: return (HGDIOBJ)&sg_blackPen;
    }
    return (HGDIOBJ)&sg_whiteBrush;
}

static HGDIOBJ sg_SelectObject(HDC h, HGDIOBJ g)
{
    SgDC *d = SGD(h);
    SgObj *o = (SgObj *)g, *prev = NULL;
    if (!d || !o) return NULL;
    switch (o->kind) {
    case SG_PEN: prev = d->pen; d->pen = o; break;
    case SG_BRUSH: prev = d->brush; d->brush = o; break;
    case SG_FONT: prev = d->font; d->font = o; break;
    }
    return (HGDIOBJ)prev;
}

static BOOL sg_DeleteObject(HGDIOBJ g) { (void)g; return 1; } /* objects live as long as the program */

static BOOL sg_MoveToEx(HDC h, int x, int y, POINT *p)
{
    SgDC *d = SGD(h);
    if (p) { p->x = d->curX; p->y = d->curY; }
    d->curX = x; d->curY = y;
    return 1;
}

static BOOL sg_LineTo(HDC h, int x, int y)
{
    SgDC *d = SGD(h);
    sg_line(d, d->curX, d->curY, x, y, d->pen, 0);
    d->curX = x; d->curY = y;
    return 1;
}

static BOOL sg_Polyline(HDC h, const POINT *p, int n)
{
    SgDC *d = SGD(h);
    int i;
    for (i = 1; i < n; i++) sg_line(d, p[i - 1].x, p[i - 1].y, p[i].x, p[i].y, d->pen, i == n - 1 && d->pen->width > 1);
    return 1;
}

/* even-odd scanline fill, then the outline */
static BOOL sg_Polygon(HDC h, const POINT *p, int n)
{
    SgDC *d = SGD(h);
    int i, y, y0 = 1 << 30, y1 = -(1 << 30);
    if (n < 2) return 0;
    if (!d->brush->nul && n >= 3) {
        int xs[64];
        for (i = 0; i < n; i++) { if (p[i].y < y0) y0 = p[i].y; if (p[i].y > y1) y1 = p[i].y; }
        if (y0 < d->clip.top) y0 = d->clip.top;
        if (y1 >= d->clip.bottom) y1 = d->clip.bottom - 1;
        for (y = y0; y <= y1; y++) {
            int k = 0, a, b;
            double fy = y + 0.5;
            for (i = 0; i < n && k < 64; i++) {
                const POINT *A = &p[i], *B = &p[(i + 1) % n];
                if ((A->y <= fy && B->y > fy) || (B->y <= fy && A->y > fy))
                    xs[k++] = (int)floor(A->x + (fy - A->y) * (B->x - A->x) / (double)(B->y - A->y) + 0.5);
            }
            for (a = 1; a < k; a++) { int v = xs[a]; for (b = a - 1; b >= 0 && xs[b] > v; b--) xs[b + 1] = xs[b]; xs[b + 1] = v; }
            for (a = 0; a + 1 < k; a += 2) if (xs[a + 1] > xs[a]) sg_span(d, xs[a], xs[a + 1] - 1, y, d->brush->grey);
        }
    }
    if (!d->pen->nul) {
        for (i = 0; i < n; i++) sg_line(d, p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y, d->pen, 0);
    }
    return 1;
}

static BOOL sg_Rectangle(HDC h, int l, int t, int r, int b)
{
    SgDC *d = SGD(h);
    if (r < l) { int k = l; l = r; r = k; }
    if (b < t) { int k = t; t = b; b = k; }
    if (!d->brush->nul) sg_fillRect(d, l, t, r, b, d->brush->grey);
    if (!d->pen->nul) {
        sg_line(d, l, t, r - 1, t, d->pen, 1);
        sg_line(d, r - 1, t, r - 1, b - 1, d->pen, 1);
        sg_line(d, r - 1, b - 1, l, b - 1, d->pen, 1);
        sg_line(d, l, b - 1, l, t, d->pen, 1);
    }
    return 1;
}

static BOOL sg_Ellipse(HDC h, int l, int t, int r, int b)
{
    SgDC *d = SGD(h);
    double cx = (l + r - 1) / 2.0, cy = (t + b - 1) / 2.0, rx = (r - l - 1) / 2.0, ry = (b - t - 1) / 2.0;
    int y, x;
    if (r - l < 1 || b - t < 1) return 0;
    if (rx < 0.5 || ry < 0.5) {
        if (!d->brush->nul || !d->pen->nul) sg_fillRect(d, l, t, r, b, d->pen->nul ? d->brush->grey : d->pen->grey);
        return 1;
    }
    if (b < d->clip.top - 4 || t > d->clip.bottom + 4 || r < d->clip.left - 4 || l > d->clip.right + 4) return 1;
    if (!d->brush->nul)
        for (y = t; y < b; y++) {
            double v = (y - cy) / (ry + 0.25), u = 1 - v * v;
            int hw;
            if (u < 0) continue;
            hw = (int)floor(sqrt(u) * (rx + 0.25) + 0.5);
            sg_span(d, (int)floor(cx - hw + 0.5), (int)floor(cx + hw + 0.5), y, d->brush->grey);
        }
    if (!d->pen->nul) {
        /* outline: the ends of every row span and every column span, so it never has gaps */
        for (y = t; y < b; y++) {
            double v = (y - cy) / (ry + 0.25), u = 1 - v * v;
            int hw;
            if (u < 0) continue;
            hw = (int)floor(sqrt(u) * (rx + 0.25) + 0.5);
            sg_dot(d, (int)floor(cx - hw + 0.5), y, d->pen);
            sg_dot(d, (int)floor(cx + hw + 0.5), y, d->pen);
        }
        for (x = l; x < r; x++) {
            double v = (x - cx) / (rx + 0.25), u = 1 - v * v;
            int hh;
            if (u < 0) continue;
            hh = (int)floor(sqrt(u) * (ry + 0.25) + 0.5);
            sg_dot(d, x, (int)floor(cy - hh + 0.5), d->pen);
            sg_dot(d, x, (int)floor(cy + hh + 0.5), d->pen);
        }
    }
    return 1;
}

static int sg_FillRect(HDC h, const RECT *rc, HBRUSH br)
{
    SgObj *o = (SgObj *)(void *)br;
    if (!o || o->nul) return 1;
    sg_fillRect(SGD(h), rc->left, rc->top, rc->right, rc->bottom, o->grey);
    return 1;
}

static COLORREF sg_SetTextColor(HDC h, COLORREF c)
{
    SgDC *d = SGD(h);
    int prev = d->tgrey;
    d->tgrey = sg_grey(c);
    return RGB(prev, prev, prev);
}

static int sg_SetBkMode(HDC h, int m) { (void)h; (void)m; return 1; }
static int sg_SetStretchBltMode(HDC h, int m) { SgDC *d = SGD(h); int p = d->stretchMode; d->stretchMode = m; return p; }
static BOOL sg_SetBrushOrgEx(HDC h, int x, int y, POINT *p) { (void)h; (void)x; (void)y; if (p) { p->x = 0; p->y = 0; } return 1; }

/* draw one glyph with the given font scale; level is a drive level, 0 draws nothing */
static void sg_glyph(SgDC *d, int x, int y, unsigned char ch, int f, int lv)
{
    const unsigned char *g;
    int r, c, sx = SG_FSX[f], sy = SG_FSY[f];
    if (ch < 32 || ch > 126) ch = ch == '\t' || ch == ' ' ? ' ' : '?';
    if (ch == ' ') return;
    if (x + 8 * sx <= d->clip.left || x >= d->clip.right || y + 8 * sy <= d->clip.top || y >= d->clip.bottom) return;
    g = FONT8[ch - 32];
    for (r = 0; r < 8; r++) {
        unsigned bits = g[r];
        int yy, k;
        if (!bits) continue;
        for (k = 0; k < sy; k++) {
            unsigned char *row;
            yy = y + r * sy + k;
            if (yy < d->clip.top || yy >= d->clip.bottom) continue;
            row = d->px + (size_t)yy * d->w;
            for (c = 0; c < 8; c++)
                if (bits & (1u << c)) {
                    int xx = x + c * sx, j;
                    for (j = 0; j < sx; j++, xx++)
                        if (xx >= d->clip.left && xx < d->clip.right) row[xx] = (unsigned char)lv;
                }
        }
    }
}

static BOOL sg_TextOutA(HDC h, int x, int y, const char *s, int n)
{
    SgDC *d = SGD(h);
    int f = d->font->font, cw = SG_FCW[f], lv = sg_tlv(d->tgrey), i;
    /* black text (level 0) is still drawn: it cuts dark letters out of a lit bar (reverse video) */
    if (n <= 0) return 1;
    for (i = 0; i < n; i++) sg_glyph(d, x + i * cw, y, (unsigned char)s[i], f, lv);
    return 1;
}

static BOOL sg_GetTextExtentPoint32A(HDC h, const char *s, int n, SIZE *sz)
{
    SgDC *d = SGD(h);
    int f = d->font->font;
    (void)s;
    sz->cx = n * SG_FCW[f];
    sz->cy = SG_FLH[f];
    return 1;
}

static BOOL sg_GetTextMetricsA(HDC h, TEXTMETRICA *tm)
{
    SgDC *d = SGD(h);
    int f = d->font->font;
    memset(tm, 0, sizeof *tm);
    tm->tmHeight = SG_FLH[f];
    tm->tmAveCharWidth = SG_FCW[f];
    return 1;
}

static int sg_SaveDC(HDC h)
{
    SgDC *d = SGD(h);
    SgState *s;
    if (d->sp >= (int)(sizeof d->stk / sizeof *d->stk)) return d->sp;
    s = &d->stk[d->sp++];
    s->pen = d->pen; s->brush = d->brush; s->font = d->font; s->tgrey = d->tgrey; s->clip = d->clip;
    return d->sp;
}

static BOOL sg_RestoreDC(HDC h, int id)
{
    SgDC *d = SGD(h);
    SgState *s;
    if (id < 0) id = d->sp + id + 1;
    if (id < 1 || id > d->sp) return 0;
    s = &d->stk[id - 1];
    d->pen = s->pen; d->brush = s->brush; d->font = s->font; d->tgrey = s->tgrey; d->clip = s->clip;
    d->sp = id - 1;
    return 1;
}

static int sg_IntersectClipRect(HDC h, int l, int t, int r, int b)
{
    SgDC *d = SGD(h);
    if (l > d->clip.left) d->clip.left = l;
    if (t > d->clip.top) d->clip.top = t;
    if (r < d->clip.right) d->clip.right = r;
    if (b < d->clip.bottom) d->clip.bottom = b;
    if (d->clip.right < d->clip.left) d->clip.right = d->clip.left;
    if (d->clip.bottom < d->clip.top) d->clip.bottom = d->clip.top;
    return 2;
}

/* 32bpp 0x00RRGGBB source, top-down when biHeight < 0; box-filtered when shrinking */
static int sg_StretchDIBits(HDC h, int x, int y, int w, int hh, int sx0, int sy0, int sw, int sh,
                            const void *bits, const BITMAPINFO *bi, UINT usage, DWORD rop)
{
    SgDC *d = SGD(h);
    const DWORD *src = (const DWORD *)bits;
    int bw = bi->bmiHeader.biWidth, bh = bi->bmiHeader.biHeight, up = bh > 0, X, Y;
    (void)usage; (void)rop;
    if (bh < 0) bh = -bh;
    if (w <= 0 || hh <= 0 || sw <= 0 || sh <= 0 || !src) return 0;
    for (Y = 0; Y < hh; Y++) {
        int yy = y + Y, a0 = sy0 + Y * sh / hh, a1 = sy0 + (Y + 1) * sh / hh;
        if (yy < d->clip.top || yy >= d->clip.bottom) continue;
        if (a1 <= a0) a1 = a0 + 1;
        for (X = 0; X < w; X++) {
            int xx = x + X, b0 = sx0 + X * sw / w, b1 = sx0 + (X + 1) * sw / w, i, j, sum = 0, cnt = 0;
            if (xx < d->clip.left || xx >= d->clip.right) continue;
            if (b1 <= b0) b1 = b0 + 1;
            for (j = a0; j < a1 && j < bh; j++)
                for (i = b0; i < b1 && i < bw; i++) {
                    DWORD c = src[(size_t)(up ? bh - 1 - j : j) * bw + i];
                    int r = (int)((c >> 16) & 255), g = (int)((c >> 8) & 255), b = (int)(c & 255), m = r > g ? r : g;
                    sum += m > b ? m : b;
                    cnt++;
                }
            d->px[(size_t)yy * d->w + xx] = (unsigned char)sg_lv(cnt ? sum / cnt : 0, xx, yy);
        }
    }
    return hh;
}

/* ---------------------------------------------- redirect the panel code */
#define CreatePen sg_CreatePen
#define CreateSolidBrush sg_CreateSolidBrush
#define CreateFontA sg_CreateFontA
#define GetStockObject sg_GetStockObject
#define SelectObject sg_SelectObject
#define DeleteObject sg_DeleteObject
#define MoveToEx sg_MoveToEx
#define LineTo sg_LineTo
#define Polyline sg_Polyline
#define Polygon sg_Polygon
#define Rectangle sg_Rectangle
#define Ellipse sg_Ellipse
#define FillRect sg_FillRect
#define SetTextColor sg_SetTextColor
#define SetBkMode sg_SetBkMode
#define SetStretchBltMode sg_SetStretchBltMode
#define SetBrushOrgEx sg_SetBrushOrgEx
#define TextOutA sg_TextOutA
#define GetTextExtentPoint32A sg_GetTextExtentPoint32A
#define GetTextMetricsA sg_GetTextMetricsA
#define SaveDC sg_SaveDC
#define RestoreDC sg_RestoreDC
#define IntersectClipRect sg_IntersectClipRect
#define StretchDIBits sg_StretchDIBits

#endif
