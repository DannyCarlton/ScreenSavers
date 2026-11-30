/*
 * gdiweb.h - the small subset of Win32 GDI used by the screensavers, implemented for the browser.
 * Every drawing call is forwarded to JavaScript (docs/gdi.js), which draws on an HTML canvas.
 * Compiled with clang --target=wasm32-wasi; see the "web" target in the Makefile.
 */
#ifndef GDIWEB_H
#define GDIWEB_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

#define GDI_IMPORT(n) __attribute__((import_module("gdi"), import_name(#n)))
GDI_IMPORT(createPen) int gw_createPen(int style, int width, unsigned color);
GDI_IMPORT(createBrush) int gw_createBrush(unsigned color);
GDI_IMPORT(createFont) int gw_createFont(int height, int weight, const char *face);
GDI_IMPORT(stockObject) int gw_stockObject(int which);
GDI_IMPORT(selectObject) int gw_selectObject(int id);
GDI_IMPORT(moveTo) void gw_moveTo(int x, int y);
GDI_IMPORT(lineTo) void gw_lineTo(int x, int y);
GDI_IMPORT(polyline) void gw_polyline(const POINT *p, int n);
GDI_IMPORT(polygon) void gw_polygon(const POINT *p, int n);
GDI_IMPORT(ellipse) void gw_ellipse(int l, int t, int r, int b);
GDI_IMPORT(rectangle) void gw_rectangle(int l, int t, int r, int b);
GDI_IMPORT(fillRect) void gw_fillRect(int l, int t, int r, int b, int brush);
GDI_IMPORT(setTextColor) void gw_setTextColor(unsigned color);
GDI_IMPORT(textOut) void gw_textOut(int x, int y, const char *s, int n);
GDI_IMPORT(textOutW) void gw_textOutW(int x, int y, const WCHAR *s, int n, const int *dx);
GDI_IMPORT(textWidth) int gw_textWidth(const char *s, int n);
GDI_IMPORT(fontHeight) int gw_fontHeight(void);
GDI_IMPORT(fontWidth) int gw_fontWidth(void);
GDI_IMPORT(saveDC) int gw_saveDC(void);
GDI_IMPORT(restoreDC) void gw_restoreDC(int id);
GDI_IMPORT(clipRect) void gw_clipRect(int l, int t, int r, int b);
GDI_IMPORT(now) void gw_now(int *parts);
GDI_IMPORT(stretch) void gw_stretch(int x, int y, int w, int h, int sx, int sy, int sw, int sh,
                                    const void *bits, int bw, int bh, int smooth);

#define H2I(h) ((int)(intptr_t)(h))
#define I2H(i) ((void *)(intptr_t)(i))

static int gw_stretchMode = HALFTONE;

static HPEN CreatePen(int s, int w, COLORREF c) { return I2H(gw_createPen(s, w, c)); }
static HBRUSH CreateSolidBrush(COLORREF c) { return I2H(gw_createBrush(c)); }
static HFONT CreateFontA(int h, int a, int b, int c, int wt, int i, int u, int s, int cs, int op, int cp, int q, int pf, const char *face)
{
    (void)a; (void)b; (void)c; (void)i; (void)u; (void)s; (void)cs; (void)op; (void)cp; (void)q; (void)pf;
    return I2H(gw_createFont(h < 0 ? -h : h, wt, face));
}
static HGDIOBJ GetStockObject(int i) { return I2H(gw_stockObject(i)); }
static HGDIOBJ SelectObject(HDC h, HGDIOBJ g) { (void)h; return g ? I2H(gw_selectObject(H2I(g))) : NULL; }
static BOOL MoveToEx(HDC h, int x, int y, POINT *p) { (void)h; (void)p; gw_moveTo(x, y); return 1; }
static BOOL LineTo(HDC h, int x, int y) { (void)h; gw_lineTo(x, y); return 1; }
static BOOL Polyline(HDC h, const POINT *p, int n) { (void)h; gw_polyline(p, n); return 1; }
static BOOL Polygon(HDC h, const POINT *p, int n) { (void)h; gw_polygon(p, n); return 1; }
static BOOL Ellipse(HDC h, int l, int t, int r, int b) { (void)h; gw_ellipse(l, t, r, b); return 1; }
static BOOL Rectangle(HDC h, int l, int t, int r, int b) { (void)h; gw_rectangle(l, t, r, b); return 1; }
static int FillRect(HDC h, const RECT *r, HBRUSH br) { (void)h; gw_fillRect(r->left, r->top, r->right, r->bottom, H2I(br)); return 1; }
static COLORREF SetTextColor(HDC h, COLORREF c) { (void)h; gw_setTextColor(c); return 0; }
static int SetBkMode(HDC h, int m) { (void)h; (void)m; return 1; }
static BOOL TextOutA(HDC h, int x, int y, const char *s, int n) { (void)h; if (n > 0) gw_textOut(x, y, s, n); return 1; }
static BOOL ExtTextOutW(HDC h, int x, int y, UINT o, const RECT *rc, const WCHAR *s, int n, const int *dx)
{
    (void)h; (void)o; (void)rc;
    if (n > 0) gw_textOutW(x, y, s, n, dx);
    return 1;
}
static BOOL GetTextExtentPoint32A(HDC h, const char *s, int n, SIZE *sz) { (void)h; sz->cx = gw_textWidth(s, n); sz->cy = gw_fontHeight(); return 1; }
static BOOL GetTextMetricsA(HDC h, TEXTMETRICA *tm) { (void)h; tm->tmHeight = gw_fontHeight(); tm->tmAveCharWidth = gw_fontWidth(); return 1; }
static int SaveDC(HDC h) { (void)h; return gw_saveDC(); }
static BOOL RestoreDC(HDC h, int id) { (void)h; gw_restoreDC(id); return 1; }
static int IntersectClipRect(HDC h, int l, int t, int r, int b) { (void)h; gw_clipRect(l, t, r, b); return 1; }
static int SetStretchBltMode(HDC h, int m) { (void)h; gw_stretchMode = m; return 1; }
static BOOL SetBrushOrgEx(HDC h, int x, int y, POINT *p) { (void)h; (void)x; (void)y; (void)p; return 1; }
static int StretchDIBits(HDC h, int x, int y, int w, int hh, int sx, int sy, int sw, int sh, const void *bits, const BITMAPINFO *bi, int u, DWORD rop)
{
    int bh = bi->bmiHeader.biHeight < 0 ? -bi->bmiHeader.biHeight : bi->bmiHeader.biHeight;
    (void)h; (void)u; (void)rop;
    gw_stretch(x, y, w, hh, sx, sy, sw, sh, bits, bi->bmiHeader.biWidth, bh, gw_stretchMode == HALFTONE);
    return hh;
}
static BOOL OffsetRect(RECT *r, int dx, int dy) { r->left += dx; r->right += dx; r->top += dy; r->bottom += dy; return 1; }
static BOOL SetRect(RECT *r, int l, int t, int rr, int b) { r->left = l; r->top = t; r->right = rr; r->bottom = b; return 1; }
static void GetSystemTime(SYSTEMTIME *st)
{
    int p[8];
    gw_now(p);
    st->wYear = (unsigned short)p[0]; st->wMonth = (unsigned short)p[1]; st->wDayOfWeek = (unsigned short)p[2]; st->wDay = (unsigned short)p[3];
    st->wHour = (unsigned short)p[4]; st->wMinute = (unsigned short)p[5]; st->wSecond = (unsigned short)p[6]; st->wMilliseconds = (unsigned short)p[7];
}

#endif
