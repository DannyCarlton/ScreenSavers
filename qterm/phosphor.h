/*
 * phosphor.h - turns the low-resolution drive buffer into a CRT picture.
 *
 * Each monitor gets a "Hercules-like" frame buffer of roughly 360 lines with tall pixels
 * (2 x 3 screen pixels on a 1080p monitor, the same shape as a Hercules card's 720 x 348 on
 * a 4:3 tube). Every frame:
 *   1. persistence - lit pixels fade out over a few hundredths of a second instead of
 *      switching off at once, so moving things leave a short trail;
 *   2. glow - a blurred copy is added back, giving every letter and line a soft halo;
 *   3. the result is coloured with the phosphor (green P1, amber P3 or white P4) and
 *      scaled up to the screen, with an optional dark gap between scan lines.
 */
#ifndef PHOSPHOR_H
#define PHOSPHOR_H

enum { PH_GREEN, PH_AMBER, PH_WHITE };

typedef struct {
    int W, H;                 /* monitor (or preview box) size in screen pixels */
    int vw, vh, sx, sy;       /* virtual frame buffer size and scale */
    int ox, oy;               /* where the scaled picture starts inside the monitor */
    unsigned char *drive;     /* what the panels drew this frame */
    unsigned char *persist;   /* phosphor afterglow */
    unsigned short *t1, *t2;  /* glow work buffers */
    int *row;                 /* one row of final values */
    DWORD pal[1024];
    int rowK[16];             /* brightness of each screen row inside one virtual row, /256 */
    int glow;
} Phos;

static void PhosPalette(Phos *p, int phos, double bright)
{
    static const int KX[7] = { 0, 40, 110, 190, 255, 400, 1023 };
    static const int KC[3][7][3] = {
        { { 1, 5, 2 }, { 3, 30, 10 }, { 14, 112, 46 }, { 40, 208, 88 }, { 112, 255, 142 }, { 196, 255, 204 }, { 238, 255, 238 } },
        { { 5, 2, 0 }, { 34, 15, 0 }, { 132, 64, 0 }, { 236, 142, 0 }, { 255, 192, 58 }, { 255, 226, 152 }, { 255, 246, 222 } },
        { { 3, 4, 5 }, { 26, 28, 32 }, { 104, 108, 116 }, { 192, 197, 204 }, { 238, 242, 247 }, { 255, 255, 255 }, { 255, 255, 255 } } };
    int i, k, ph = phos < 0 || phos > 2 ? 0 : phos;
    for (i = 0; i < 1024; i++) {
        double t, c[3];
        int j;
        for (k = 0; k < 5 && i > KX[k + 1]; k++) {}
        t = (double)(i - KX[k]) / (KX[k + 1] - KX[k]);
        if (t > 1) t = 1;
        for (j = 0; j < 3; j++) {
            c[j] = KC[ph][k][j] + (KC[ph][k + 1][j] - KC[ph][k][j]) * t;
            c[j] *= bright;
            if (c[j] > 255) c[j] = 255;
        }
        p->pal[i] = ((DWORD)c[0] << 16) | ((DWORD)c[1] << 8) | (DWORD)c[2];
    }
}

static void PhosScanlines(Phos *p, int on)
{
    int j;
    for (j = 0; j < p->sy && j < 16; j++) p->rowK[j] = 256;
    if (!on || p->sy < 2) return;
    p->rowK[p->sy - 1] = p->sy == 2 ? 120 : 100;              /* the dark gap */
    if (p->sy >= 4) p->rowK[p->sy - 2] = 220;
    if (p->sy >= 3) p->rowK[0] = 236;
}

/* mini: the little preview box in Screen Saver Settings, drawn at 1:1 */
static int PhosInit(Phos *p, int W, int H, int mini, int phos, double bright, int scan, int glow)
{
    int base = W < H ? W : H;
    memset(p, 0, sizeof *p);
    p->W = W; p->H = H;
    if (mini) { p->sx = 1; p->sy = 1; }
    else {
        p->sy = (base + 180) / 360;
        if (p->sy < 2) p->sy = 2;
        if (p->sy > 16) p->sy = 16;
        p->sx = (p->sy * 2 + 1) / 3;
        if (p->sx < 1) p->sx = 1;
    }
    p->vw = W / p->sx;
    p->vh = H / p->sy;
    if (p->vw < 8) p->vw = 8;
    if (p->vh < 8) p->vh = 8;
    p->ox = (W - p->vw * p->sx) / 2;
    p->oy = (H - p->vh * p->sy) / 2;
    p->glow = glow;
    p->drive = (unsigned char *)calloc((size_t)p->vw * p->vh, 1);
    p->persist = (unsigned char *)calloc((size_t)p->vw * p->vh, 1);
    p->t1 = (unsigned short *)calloc((size_t)p->vw * p->vh, sizeof(unsigned short));
    p->t2 = (unsigned short *)calloc((size_t)p->vw * p->vh, sizeof(unsigned short));
    p->row = (int *)calloc((size_t)p->vw + 1, sizeof(int));
    PhosPalette(p, phos, bright);
    PhosScanlines(p, scan);
    return p->drive && p->persist && p->t1 && p->t2 && p->row;
}

/* separable box blur: horizontal radius rx, vertical radius ry, result is the average.
   Both passes run along rows (the vertical one keeps a running sum per column) to stay cache-friendly. */
static void PhosBlur(Phos *p, const unsigned short *src, unsigned short *tmp, unsigned short *dst, int rx, int ry)
{
    int w = p->vw, h = p->vh, x, y, ih = 65536 / (rx * 2 + 1), iv = 65536 / (ry * 2 + 1);
    int *cs = p->row;
    for (y = 0; y < h; y++) {
        const unsigned short *s = src + (size_t)y * w;
        unsigned short *t = tmp + (size_t)y * w;
        int sum = 0;
        for (x = 0; x <= rx && x < w; x++) sum += s[x];
        for (x = 0; x < w; x++) {
            t[x] = (unsigned short)((sum * ih) >> 16);
            if (x - rx >= 0) sum -= s[x - rx];
            if (x + rx + 1 < w) sum += s[x + rx + 1];
        }
    }
    for (x = 0; x < w; x++) cs[x] = 0;
    for (y = 0; y <= ry && y < h; y++) { const unsigned short *t = tmp + (size_t)y * w; for (x = 0; x < w; x++) cs[x] += t[x]; }
    for (y = 0; y < h; y++) {
        unsigned short *o = dst + (size_t)y * w;
        for (x = 0; x < w; x++) o[x] = (unsigned short)((cs[x] * iv) >> 16);
        if (y - ry >= 0) { const unsigned short *t = tmp + (size_t)(y - ry) * w; for (x = 0; x < w; x++) cs[x] -= t[x]; }
        if (y + ry + 1 < h) { const unsigned short *t = tmp + (size_t)(y + ry + 1) * w; for (x = 0; x < w; x++) cs[x] += t[x]; }
    }
}

/* out: top-left pixel of this monitor in a 32bpp top-down buffer; pitch in pixels */
static void PhosFrame(Phos *p, double dt, DWORD *out, int pitch)
{
    int n = p->vw * p->vh, i, x, y, j, k;
    int decay = (int)(256 * exp(-(dt > 0 ? dt : 0.03) / 0.035));
    unsigned short *g = NULL;
    DWORD bg = p->pal[0];
    for (i = 0; i < n; i++) {
        int v = (p->persist[i] * decay) >> 8, dv = p->drive[i];
        p->persist[i] = (unsigned char)(dv > v ? dv : v);
    }
    if (p->glow) {
        /* two passes of a 5 x 3 box (pixels are taller than wide) ~ a soft round halo */
        for (i = 0; i < n; i++) p->t2[i] = p->persist[i];
        PhosBlur(p, p->t2, p->t1, p->t2, 2, 1);
        PhosBlur(p, p->t2, p->t1, p->t2, 2, 1);
        g = p->t2;
    }
    /* borders left over when the monitor size is not a multiple of the scale */
    for (y = 0; y < p->H; y++) {
        DWORD *o = out + (size_t)y * pitch;
        if (y < p->oy || y >= p->oy + p->vh * p->sy) { for (x = 0; x < p->W; x++) o[x] = bg; continue; }
        for (x = 0; x < p->ox; x++) o[x] = bg;
        for (x = p->ox + p->vw * p->sx; x < p->W; x++) o[x] = bg;
    }
    for (y = 0; y < p->vh; y++) {
        const unsigned char *c = p->persist + (size_t)y * p->vw;
        int *r = p->row;
        if (g) {
            const unsigned short *gg = g + (size_t)y * p->vw;
            for (x = 0; x < p->vw; x++) r[x] = c[x] + gg[x] * 5 / 4;
        } else for (x = 0; x < p->vw; x++) r[x] = c[x];
        r[p->vw] = r[p->vw - 1];
        for (j = 0; j < p->sy; j++) {
            DWORD *o = out + (size_t)(p->oy + y * p->sy + j) * pitch + p->ox;
            int K = p->rowK[j];
            if (p->sx == 1) {
                for (x = 0; x < p->vw; x++) { int v = (r[x] * K) >> 8; o[x] = p->pal[v > 1023 ? 1023 : v]; }
            } else {
                for (x = 0; x < p->vw; x++) {
                    int v = (r[x] * K) >> 8, v2 = (((r[x] * 3 + r[x + 1]) >> 2) * K) >> 8;
                    DWORD a = p->pal[v > 1023 ? 1023 : v], b = p->pal[v2 > 1023 ? 1023 : v2];
                    for (k = 0; k < p->sx - 1; k++) *o++ = a;
                    *o++ = b;
                }
            }
        }
    }
}

#endif
