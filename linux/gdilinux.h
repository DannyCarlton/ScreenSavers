/*
 * gdilinux.h - the small subset of Win32 GDI used by the screensavers, implemented with cairo for Linux.
 * It is the Linux counterpart of web/gdiweb.h (browser) and follows docs/gdi.js call for call, so the
 * panel code in ops-console/ compiles unchanged.
 *
 * All drawing goes to one cairo image surface chosen with gl_Begin(); the HDC arguments are ignored,
 * exactly as in the browser build.
 */
#ifndef GDILINUX_H
#define GDILINUX_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <cairo.h>

typedef unsigned int COLORREF, DWORD, UINT;
typedef unsigned char BYTE;
typedef int LONG;
typedef int BOOL;
typedef uintptr_t UINT_PTR;
typedef unsigned short WCHAR;
typedef void *HGDIOBJ, *HDC, *HPEN, *HBRUSH, *HFONT;
typedef struct { LONG x, y; } POINT;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG cx, cy; } SIZE;
typedef struct { LONG tmHeight, tmAveCharWidth; } TEXTMETRICA;
typedef struct { unsigned short wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
typedef struct {
    DWORD biSize; LONG biWidth, biHeight; unsigned short biPlanes, biBitCount;
    DWORD biCompression, biSizeImage; LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER bmiHeader; DWORD bmiColors[1]; } BITMAPINFO;

#define RGB(r, g, b) ((COLORREF)(((BYTE)(r)) | ((COLORREF)(BYTE)(g) << 8) | ((COLORREF)(BYTE)(b) << 16)))
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)((c) >> 8))
#define GetBValue(c) ((BYTE)((c) >> 16))
#define PS_SOLID 0
#define TRANSPARENT 1
#define NULL_BRUSH 5
#define NULL_PEN 8
#define FW_NORMAL 400
#define FW_BOLD 700
#define ANSI_CHARSET 0
#define OUT_TT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define ANTIALIASED_QUALITY 0
#define FIXED_PITCH 0
#define FF_MODERN 0
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define SRCCOPY 0
#define COLORONCOLOR 3
#define HALFTONE 4
#define CALLBACK
#define WINAPI
#define _snprintf snprintf
#define _vsnprintf vsnprintf

/* ------------------------------------------------------------- GDI objects */
enum { GL_PEN = 1, GL_BRUSH, GL_FONT };
typedef struct {
    int kind, none, width;
    double r, g, b;
    cairo_scaled_font_t *sf;   /* fonts */
    double ascent;
    int height, cw;            /* fonts: line height and average character width (rounded) */
    double adv;                /* fonts: exact advance of one character */
} GlObj;

static GlObj gl_nullPen = { GL_PEN, 1, 1, 0, 0, 0, NULL, 0, 0, 0, 0 };
static GlObj gl_nullBrush = { GL_BRUSH, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0 };

typedef struct { GlObj *pen, *brush, *font; double tr, tg, tb; int cx, cy; } GlState;

static struct {
    cairo_t *cr;
    cairo_surface_t *measure;   /* 1x1 surface for text measuring before gl_Begin() */
    cairo_t *mcr;
    GlState st;
    GlState stk[64];
    int sp, pathOpen, stretchMode;
    GlObj *pathPen;
} gl = { NULL, NULL, NULL, { &gl_nullPen, &gl_nullBrush, NULL, 1, 1, 1, 0, 0 }, { { 0 } }, 0, 0, 4, NULL };

static GlObj *gl_new(int kind, COLORREF c)
{
    GlObj *o = (GlObj *)calloc(1, sizeof(GlObj));
    if (!o) { fprintf(stderr, "out of memory\n"); exit(1); }
    o->kind = kind;
    o->r = GetRValue(c) / 255.0; o->g = GetGValue(c) / 255.0; o->b = GetBValue(c) / 255.0;
    return o;
}

/* a cairo context for drawing, or for measuring text when nothing is being drawn */
static cairo_t *gl_cr(void)
{
    if (gl.cr) return gl.cr;
    if (!gl.mcr) {
        gl.measure = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1, 1);
        gl.mcr = cairo_create(gl.measure);
    }
    return gl.mcr;
}

static void gl_flush(void)
{
    if (!gl.pathOpen) return;
    gl.pathOpen = 0;
    if (!gl.cr) return;
    if (!gl.pathPen->none) {
        cairo_set_source_rgb(gl.cr, gl.pathPen->r, gl.pathPen->g, gl.pathPen->b);
        cairo_set_line_width(gl.cr, gl.pathPen->width);
        cairo_stroke(gl.cr);
    } else cairo_new_path(gl.cr);
}

/* consecutive lines with the same pen are stroked together, as in docs/gdi.js */
static void gl_openPath(void)
{
    if (gl.pathOpen && gl.pathPen == gl.st.pen) return;
    gl_flush();
    if (gl.cr) cairo_new_path(gl.cr);
    gl.pathOpen = 1;
    gl.pathPen = gl.st.pen;
}

static double gl_off(void) { return gl.st.pen->width % 2 == 1 ? 0.5 : 0; }

static void gl_fillStroke(void)
{
    cairo_t *c = gl.cr;
    if (!gl.st.brush->none) {
        cairo_set_source_rgb(c, gl.st.brush->r, gl.st.brush->g, gl.st.brush->b);
        if (gl.st.pen->none) cairo_fill(c); else cairo_fill_preserve(c);
    }
    if (!gl.st.pen->none) {
        cairo_set_source_rgb(c, gl.st.pen->r, gl.st.pen->g, gl.st.pen->b);
        cairo_set_line_width(c, gl.st.pen->width);
        cairo_stroke(c);
    }
    cairo_new_path(c);
}

/* start drawing on a cairo image surface (CAIRO_FORMAT_RGB24) */
static void gl_Begin(cairo_surface_t *surf)
{
    if (gl.cr) cairo_destroy(gl.cr);
    gl.cr = cairo_create(surf);
    gl.sp = 0;
    gl.pathOpen = 0;
    cairo_set_line_cap(gl.cr, CAIRO_LINE_CAP_BUTT);
    cairo_set_line_join(gl.cr, CAIRO_LINE_JOIN_MITER);
}

/* finish a frame: stroke anything pending and unwind SaveDC levels left open */
static void gl_EndFrame(void)
{
    gl_flush();
    while (gl.sp > 0) { gl.sp--; cairo_restore(gl.cr); gl.st = gl.stk[gl.sp]; }
    cairo_reset_clip(gl.cr);
    cairo_surface_flush(cairo_get_target(gl.cr));
}

/* ------------------------------------------------------------------- objects */
static HPEN CreatePen(int s, int w, COLORREF c)
{
    GlObj *o = gl_new(GL_PEN, c);
    (void)s;
    o->width = w < 1 ? 1 : w;
    return o;
}

static HBRUSH CreateSolidBrush(COLORREF c) { return gl_new(GL_BRUSH, c); }

static HFONT CreateFontA(int h, int a, int b, int c, int wt, int i, int u, int s, int cs, int op, int cp, int q, int pf, const char *face)
{
    GlObj *o = gl_new(GL_FONT, 0);
    cairo_font_face_t *ff;
    cairo_matrix_t fm, ctm;
    cairo_font_options_t *fo;
    cairo_font_extents_t fe;
    cairo_text_extents_t te;
    (void)a; (void)b; (void)c; (void)i; (void)u; (void)s; (void)cs; (void)op; (void)cp; (void)q; (void)pf; (void)face;
    if (h < 0) h = -h;
    if (h < 1) h = 1;
    /* Consolas is a Windows font; "monospace" lets fontconfig pick the system's fixed-width font */
    ff = cairo_toy_font_face_create("monospace", CAIRO_FONT_SLANT_NORMAL, wt >= FW_BOLD ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_matrix_init_scale(&fm, h, h);
    cairo_matrix_init_identity(&ctm);
    fo = cairo_font_options_create();
    cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_GRAY);
    o->sf = cairo_scaled_font_create(ff, &fm, &ctm, fo);
    cairo_font_options_destroy(fo);
    cairo_font_face_destroy(ff);
    cairo_scaled_font_extents(o->sf, &fe);
    o->ascent = fe.ascent;
    o->height = (int)floor(fe.ascent + fe.descent + 0.5);
    if (o->height < 1) o->height = 1;
    cairo_scaled_font_text_extents(o->sf, "xxxxxxxxxx", &te);
    o->adv = te.x_advance / 10.0;
    o->cw = (int)floor(o->adv + 0.5);
    if (o->cw < 1) o->cw = 1;
    return o;
}

static HGDIOBJ GetStockObject(int i) { return i == NULL_PEN ? (HGDIOBJ)&gl_nullPen : (HGDIOBJ)&gl_nullBrush; }

static HGDIOBJ SelectObject(HDC h, HGDIOBJ g)
{
    GlObj *o = (GlObj *)g, *old = NULL;
    (void)h;
    if (!o) return NULL;
    switch (o->kind) {
    case GL_PEN:
        old = gl.st.pen;
        if (gl.pathOpen && gl.pathPen != o) gl_flush();
        gl.st.pen = o;
        break;
    case GL_BRUSH: old = gl.st.brush; gl.st.brush = o; break;
    case GL_FONT: old = gl.st.font; gl.st.font = o; break;
    }
    return old;
}

/* -------------------------------------------------------------------- shapes */
static BOOL MoveToEx(HDC h, int x, int y, POINT *p) { (void)h; (void)p; gl.st.cx = x; gl.st.cy = y; return 1; }

static BOOL LineTo(HDC h, int x, int y)
{
    (void)h;
    if (!gl.st.pen->none && gl.cr) {
        double o = gl_off();
        gl_openPath();
        cairo_move_to(gl.cr, gl.st.cx + o, gl.st.cy + o);
        cairo_line_to(gl.cr, x + o, y + o);
    }
    gl.st.cx = x; gl.st.cy = y;
    return 1;
}

static BOOL Polyline(HDC h, const POINT *p, int n)
{
    double o;
    int i;
    (void)h;
    if (n < 2 || gl.st.pen->none || !gl.cr) return 1;
    o = gl_off();
    gl_openPath();
    cairo_move_to(gl.cr, p[0].x + o, p[0].y + o);
    for (i = 1; i < n; i++) cairo_line_to(gl.cr, p[i].x + o, p[i].y + o);
    return 1;
}

static BOOL Polygon(HDC h, const POINT *p, int n)
{
    double o;
    int i;
    (void)h;
    if (n < 3 || !gl.cr) return 1;
    gl_flush();
    o = gl_off();
    cairo_new_path(gl.cr);
    cairo_move_to(gl.cr, p[0].x + o, p[0].y + o);
    for (i = 1; i < n; i++) cairo_line_to(gl.cr, p[i].x + o, p[i].y + o);
    cairo_close_path(gl.cr);
    gl_fillStroke();
    return 1;
}

static BOOL Ellipse(HDC h, int l, int t, int r, int b)
{
    double rx = (r - l) / 2.0, ry = (b - t) / 2.0;
    (void)h;
    if (!gl.cr) return 1;
    gl_flush();
    if (rx <= 0 || ry <= 0) return 1;
    cairo_new_path(gl.cr);
    cairo_save(gl.cr);
    cairo_translate(gl.cr, l + rx, t + ry);
    cairo_scale(gl.cr, rx, ry);
    cairo_arc(gl.cr, 0, 0, 1, 0, 2 * M_PI);
    cairo_restore(gl.cr);
    gl_fillStroke();
    return 1;
}

static BOOL Rectangle(HDC h, int l, int t, int r, int b)
{
    cairo_t *c = gl.cr;
    (void)h;
    if (!c) return 1;
    gl_flush();
    if (!gl.st.brush->none) {
        cairo_set_source_rgb(c, gl.st.brush->r, gl.st.brush->g, gl.st.brush->b);
        cairo_rectangle(c, l, t, r - l, b - t);
        cairo_fill(c);
    }
    if (!gl.st.pen->none) {
        double o = gl_off();
        cairo_set_source_rgb(c, gl.st.pen->r, gl.st.pen->g, gl.st.pen->b);
        cairo_set_line_width(c, gl.st.pen->width);
        cairo_rectangle(c, l + o, t + o, r - l - 1, b - t - 1);
        cairo_stroke(c);
    }
    return 1;
}

static int FillRect(HDC h, const RECT *r, HBRUSH br)
{
    GlObj *o = (GlObj *)br;
    (void)h;
    if (!o || o->none || !gl.cr) return 1;
    gl_flush();
    cairo_set_source_rgb(gl.cr, o->r, o->g, o->b);
    cairo_rectangle(gl.cr, r->left, r->top, r->right - r->left, r->bottom - r->top);
    cairo_fill(gl.cr);
    return 1;
}

/* ---------------------------------------------------------------------- text */
static COLORREF SetTextColor(HDC h, COLORREF c)
{
    (void)h;
    gl.st.tr = GetRValue(c) / 255.0; gl.st.tg = GetGValue(c) / 255.0; gl.st.tb = GetBValue(c) / 255.0;
    return 0;
}

static int SetBkMode(HDC h, int m) { (void)h; (void)m; return 1; }

/* the panels write plain ANSI (Windows-1252) text; cairo wants UTF-8 */
static void gl_utf8(const char *s, int n, char *out, int cap)
{
    int i, k = 0;
    for (i = 0; i < n && k < cap - 4; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80) out[k++] = (char)c;
        else { out[k++] = (char)(0xC0 | (c >> 6)); out[k++] = (char)(0x80 | (c & 0x3F)); }
    }
    out[k] = 0;
}

static BOOL TextOutA(HDC h, int x, int y, const char *s, int n)
{
    char buf[1024];
    GlObj *f = gl.st.font;
    (void)h;
    if (n <= 0 || !gl.cr || !f) return 1;
    gl_flush();
    gl_utf8(s, n, buf, sizeof buf);
    cairo_set_scaled_font(gl.cr, f->sf);
    cairo_set_source_rgb(gl.cr, gl.st.tr, gl.st.tg, gl.st.tb);
    cairo_move_to(gl.cr, x, y + f->ascent);
    cairo_show_text(gl.cr, buf);
    cairo_new_path(gl.cr);
    return 1;
}

static void gl_box(double x, double y, double w, double hgt, double lw, int top, int bottom, int left, int right)
{
    double mx = floor(x + w / 2 - lw / 2 + 0.5), my = floor(y + hgt / 2 - lw / 2 + 0.5);
    if (left) cairo_rectangle(gl.cr, x, my, mx + lw - x, lw);
    if (right) cairo_rectangle(gl.cr, mx, my, x + w - mx, lw);
    if (top) cairo_rectangle(gl.cr, mx, y, lw, my + lw - y);
    if (bottom) cairo_rectangle(gl.cr, mx, my, lw, y + hgt - my);
    cairo_fill(gl.cr);
}

/* box-drawing and block characters are drawn as shapes so they line up in any font */
static int gl_boxChar(unsigned c, double x, double y, double w, double hgt)
{
    double lw = w / 7 < 1 ? 1 : floor(w / 7 + 0.5);
    cairo_t *cr = gl.cr;
    switch (c) {
    case 0x2500: gl_box(x, y, w, hgt, lw, 0, 0, 1, 1); return 1;
    case 0x2502: gl_box(x, y, w, hgt, lw, 1, 1, 0, 0); return 1;
    case 0x250C: gl_box(x, y, w, hgt, lw, 0, 1, 0, 1); return 1;
    case 0x2510: gl_box(x, y, w, hgt, lw, 0, 1, 1, 0); return 1;
    case 0x2514: gl_box(x, y, w, hgt, lw, 1, 0, 0, 1); return 1;
    case 0x2518: gl_box(x, y, w, hgt, lw, 1, 0, 1, 0); return 1;
    case 0x2588: cairo_rectangle(cr, x, y, w, hgt); cairo_fill(cr); return 1;
    case 0x2580: cairo_rectangle(cr, x, y, w, floor(hgt / 2 + 0.5)); cairo_fill(cr); return 1;
    case 0x2584: cairo_rectangle(cr, x, y + floor(hgt / 2 + 0.5), w, hgt - floor(hgt / 2 + 0.5)); cairo_fill(cr); return 1;
    case 0x2591: case 0x2592: case 0x2593:
        cairo_save(cr);
        cairo_rectangle(cr, x, y, w, hgt);
        cairo_clip(cr);
        cairo_paint_with_alpha(cr, c == 0x2591 ? 0.25 : c == 0x2592 ? 0.5 : 0.75);
        cairo_restore(cr);
        return 1;
    case 0x25A0: { double s = floor(w * 0.7 + 0.5); cairo_rectangle(cr, x + (w - s) / 2, y + (hgt - s) / 2, s, s); cairo_fill(cr); return 1; }
    case 0x25BC:
        cairo_move_to(cr, x + 1, y + hgt * 0.3); cairo_line_to(cr, x + w - 1, y + hgt * 0.3); cairo_line_to(cr, x + w / 2, y + hgt * 0.75);
        cairo_close_path(cr); cairo_fill(cr);
        return 1;
    }
    return 0;
}

static BOOL ExtTextOutW(HDC h, int x, int y, UINT o, const RECT *rc, const WCHAR *s, int n, const int *dx)
{
    GlObj *f = gl.st.font;
    double cx = x, cw;
    int i;
    (void)h; (void)o; (void)rc;
    if (n <= 0 || !gl.cr || !f) return 1;
    gl_flush();
    cw = dx && dx[0] ? dx[0] : f->cw;
    cairo_set_scaled_font(gl.cr, f->sf);
    cairo_set_source_rgb(gl.cr, gl.st.tr, gl.st.tg, gl.st.tb);
    for (i = 0; i < n; i++) {
        unsigned c = s[i];
        double adv = dx && dx[i] ? dx[i] : cw;
        if (c != ' ' && !gl_boxChar(c, cx, y, adv, f->height)) {
            char u[4];
            if (c < 0x80) { u[0] = (char)c; u[1] = 0; }
            else if (c < 0x800) { u[0] = (char)(0xC0 | (c >> 6)); u[1] = (char)(0x80 | (c & 0x3F)); u[2] = 0; }
            else { u[0] = (char)(0xE0 | (c >> 12)); u[1] = (char)(0x80 | ((c >> 6) & 0x3F)); u[2] = (char)(0x80 | (c & 0x3F)); u[3] = 0; }
            cairo_save(gl.cr);
            cairo_translate(gl.cr, cx, y + f->ascent);
            if (fabs(adv / f->adv - 1) > 0.002) cairo_scale(gl.cr, adv / f->adv, 1);
            cairo_move_to(gl.cr, 0, 0);
            cairo_show_text(gl.cr, u);
            cairo_restore(gl.cr);
        }
        cx += adv;
    }
    cairo_new_path(gl.cr);
    return 1;
}

static BOOL GetTextExtentPoint32A(HDC h, const char *s, int n, SIZE *sz)
{
    char buf[1024];
    cairo_text_extents_t te;
    GlObj *f = gl.st.font;
    (void)h;
    if (!f || n <= 0) { sz->cx = 0; sz->cy = f ? f->height : 12; return 1; }
    gl_utf8(s, n, buf, sizeof buf);
    cairo_scaled_font_text_extents(f->sf, buf, &te);
    sz->cx = (LONG)floor(te.x_advance + 0.5);
    sz->cy = f->height;
    return 1;
}

static BOOL GetTextMetricsA(HDC h, TEXTMETRICA *tm)
{
    GlObj *f = gl.st.font;
    (void)h;
    tm->tmHeight = f ? f->height : 12;
    tm->tmAveCharWidth = f ? f->cw : 7;
    return 1;
}

/* ------------------------------------------------------- state and clipping */
static int SaveDC(HDC h)
{
    (void)h;
    gl_flush();
    if (gl.sp >= 64) return gl.sp;
    if (gl.cr) cairo_save(gl.cr);
    gl.stk[gl.sp++] = gl.st;
    return gl.sp;
}

static BOOL RestoreDC(HDC h, int id)
{
    (void)h;
    gl_flush();
    while (gl.sp >= id && gl.sp > 0) {
        gl.sp--;
        if (gl.cr) cairo_restore(gl.cr);
        gl.st = gl.stk[gl.sp];
    }
    return 1;
}

static int IntersectClipRect(HDC h, int l, int t, int r, int b)
{
    (void)h;
    if (!gl.cr) return 1;
    gl_flush();
    cairo_new_path(gl.cr);
    cairo_rectangle(gl.cr, l, t, r - l, b - t);
    cairo_clip(gl.cr);
    return 1;
}

/* ------------------------------------------------------------------- bitmaps */
static int SetStretchBltMode(HDC h, int m) { (void)h; gl.stretchMode = m; return 1; }
static BOOL SetBrushOrgEx(HDC h, int x, int y, POINT *p) { (void)h; (void)x; (void)y; (void)p; return 1; }

static int StretchDIBits(HDC h, int x, int y, int w, int hh, int sx, int sy, int sw, int sh, const void *bits, const BITMAPINFO *bi, int u, DWORD rop)
{
    int bw = bi->bmiHeader.biWidth, bh = bi->bmiHeader.biHeight < 0 ? -bi->bmiHeader.biHeight : bi->bmiHeader.biHeight;
    cairo_surface_t *img;
    cairo_pattern_t *pat;
    (void)h; (void)u; (void)rop;
    if (!gl.cr || bw <= 0 || bh <= 0 || sw <= 0 || sh <= 0 || w <= 0 || hh <= 0) return hh;
    gl_flush();
    /* 0x00RRGGBB in native byte order is exactly CAIRO_FORMAT_RGB24 */
    img = cairo_image_surface_create_for_data((unsigned char *)(uintptr_t)bits, CAIRO_FORMAT_RGB24, bw, bh, bw * 4);
    cairo_save(gl.cr);
    cairo_new_path(gl.cr);
    cairo_rectangle(gl.cr, x, y, w, hh);
    cairo_clip(gl.cr);
    cairo_translate(gl.cr, x, y);
    cairo_scale(gl.cr, (double)w / sw, (double)hh / sh);
    cairo_set_source_surface(gl.cr, img, -sx, -sy);
    pat = cairo_get_source(gl.cr);
    cairo_pattern_set_extend(pat, CAIRO_EXTEND_PAD);
    cairo_pattern_set_filter(pat, gl.stretchMode == HALFTONE ? CAIRO_FILTER_GOOD : CAIRO_FILTER_NEAREST);
    cairo_paint(gl.cr);
    cairo_restore(gl.cr);
    cairo_surface_destroy(img);
    return hh;
}

/* ---------------------------------------------------------------- utilities */
static BOOL OffsetRect(RECT *r, int dx, int dy) { r->left += dx; r->right += dx; r->top += dy; r->bottom += dy; return 1; }
static BOOL SetRect(RECT *r, int l, int t, int rr, int b) { r->left = l; r->top = t; r->right = rr; r->bottom = b; return 1; }

static void GetSystemTime(SYSTEMTIME *st)
{
    struct timeval tv;
    struct tm tmv;
    time_t s;
    gettimeofday(&tv, NULL);
    s = tv.tv_sec;
    gmtime_r(&s, &tmv);
    st->wYear = (unsigned short)(tmv.tm_year + 1900); st->wMonth = (unsigned short)(tmv.tm_mon + 1);
    st->wDayOfWeek = (unsigned short)tmv.tm_wday; st->wDay = (unsigned short)tmv.tm_mday;
    st->wHour = (unsigned short)tmv.tm_hour; st->wMinute = (unsigned short)tmv.tm_min;
    st->wSecond = (unsigned short)tmv.tm_sec; st->wMilliseconds = (unsigned short)(tv.tv_usec / 1000);
}

#endif
