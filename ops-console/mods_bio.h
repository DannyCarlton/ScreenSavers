/* Lab / biometric panels: particle cloud, DNA, vitals, fingerprint, data table, spectrogram, molecule */

/* ------------------------------------------------------------------- cloud */
static void CloudCenters(Dash *d, double c[CLK][3])
{
    int k;
    for (k = 0; k < CLK; k++) { c[k][0] = Rf(&d->rng) * 1.4 - 0.7; c[k][1] = Rf(&d->rng) * 1.4 - 0.7; c[k][2] = Rf(&d->rng) * 1.4 - 0.7; }
}

static void InitCloud(Dash *d)
{
    int i;
    CloudCenters(d, d->clC0);
    memcpy(d->clC1, d->clC0, sizeof d->clC0);
    for (i = 0; i < CLN; i++) {
        double sg = 0.08 + (i % CLK) * 0.025;
        d->clK[i] = (unsigned char)(i % CLK);
        d->clO[i][0] = (float)(Gauss(&d->rng) * sg);
        d->clO[i][1] = (float)(Gauss(&d->rng) * sg);
        d->clO[i][2] = (float)(Gauss(&d->rng) * sg);
    }
    d->clM = 1;
    d->clNext = 6;
}

static void UpdateCloud(Dash *d, double sdt)
{
    d->clRot += sdt * 0.32;
    if (d->clM < 1) d->clM = IMIN(1.0, d->clM + sdt / 3.0);
    d->clNext -= sdt;
    if (d->clNext <= 0) {
        int k, j;
        double e = Smooth(d->clM);
        for (k = 0; k < CLK; k++) for (j = 0; j < 3; j++) d->clC0[k][j] = d->clC0[k][j] + (d->clC1[k][j] - d->clC0[k][j]) * e;
        CloudCenters(d, d->clC1);
        d->clM = 0;
        d->clNext = 7 + Rf(&d->rng) * 5;
    }
}

static void DrawCloud(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, i, k;
    double cx = (in.left + in.right) / 2.0, cy = (in.top + in.bottom) / 2.0 + d->lhS / 2;
    double S = IMIN(w, hh) * 0.36, cr = cos(d->clRot), sr = sin(d->clRot), ct = cos(0.42), st = sin(0.42);
    double e = Smooth(d->clM);
    POINT cp[CLK];
    static const int E[12][2] = { {0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7} };
    POINT cube[8];
#define PROJ3(X, Y, Z, P, DEP) do { double x1 = (X) * cr + (Z) * sr, z1 = -(X) * sr + (Z) * cr; \
        double y2 = (Y) * ct - z1 * st, z2 = (Y) * st + z1 * ct, f = 3.2 / (3.2 + z2); \
        (P).x = (LONG)(cx + x1 * f * S); (P).y = (LONG)(cy - y2 * f * S); DEP = z2; } while (0)
    if (w < 40 || hh < 40) return;
    for (i = 0; i < 8; i++) { double dep; PROJ3((i & 1) ? 1.0 : -1.0, (i & 2) ? 1.0 : -1.0, (i & 4) ? 1.0 : -1.0, cube[i], dep); (void)dep; }
    SelectObject(h, pDim);
    for (i = 0; i < 12; i++) Line(h, cube[E[i][0]].x, cube[E[i][0]].y, cube[E[i][1]].x, cube[E[i][1]].y);
    SelectObject(h, pGrid);
    for (k = -2; k <= 2; k++) {
        POINT a, b;
        double dep = 0;
        PROJ3(k * 0.5, -1.0, -1.0, a, dep); PROJ3(k * 0.5, -1.0, 1.0, b, dep); Line(h, a.x, a.y, b.x, b.y);
        PROJ3(-1.0, -1.0, k * 0.5, a, dep); PROJ3(1.0, -1.0, k * 0.5, b, dep); Line(h, a.x, a.y, b.x, b.y);
        (void)dep;
    }
    for (i = 0; i < CLN; i++) {
        int c = d->clK[i];
        double X = d->clC0[c][0] + (d->clC1[c][0] - d->clC0[c][0]) * e + d->clO[i][0];
        double Y = d->clC0[c][1] + (d->clC1[c][1] - d->clC0[c][1]) * e + d->clO[i][1];
        double Z = d->clC0[c][2] + (d->clC1[c][2] - d->clC0[c][2]) * e + d->clO[i][2];
        POINT p;
        double dep;
        int b, sz;
        PROJ3(X, Y, Z, p, dep);
        b = (int)(8 + (-dep + 1) * 3.6);
        if (b > 15) b = 15;
        if (b < 3) b = 3;
        sz = IMAX(1, d->lhS / 8) + (dep < -0.3 ? 1 : 0);
        Box(h, p.x - sz / 2, p.y - sz / 2, p.x + sz + 1, p.y + sz + 1, c == 0 ? (b > 10 ? bAccent : bRamp[b]) : bRamp[b]);
    }
    SelectObject(h, d->fS);
    for (k = 0; k < CLK; k++) {
        double dep = 0;
        PROJ3(d->clC0[k][0] + (d->clC1[k][0] - d->clC0[k][0]) * e, d->clC0[k][1] + (d->clC1[k][1] - d->clC0[k][1]) * e,
              d->clC0[k][2] + (d->clC1[k][2] - d->clC0[k][2]) * e, cp[k], dep);
        (void)dep;
        SelectObject(h, pMid);
        Line(h, cp[k].x, cp[k].y, cp[k].x + 18, cp[k].y - 14);
        LineTo(h, cp[k].x + 18 + d->cwS * 4, cp[k].y - 14);
        T(h, cp[k].x + 20, cp[k].y - 14 - d->lhS, k == 0 ? TH.accent : TH.hi, "C%d %3d", k + 1, CLN / CLK);
    }
    T(h, in.left + 6, in.top + 4, TH.hi, "%s", d->clM < 1 ? "RE-CLUSTERING..." : "CLUSTERS RESOLVED: 6");
    T(h, in.left + 6, in.bottom - d->lhS - 4, TH.mid, "SAMPLES %d  ROT %05.1f  DENSITY %.3f", CLN, fmod(d->clRot / D2R, 360.0), 0.41 + 0.05 * sin(d->t * 0.4));
#undef PROJ3
}

/* --------------------------------------------------------------------- dna */
static void InitDna(Dash *d)
{
    int i;
    for (i = 0; i < 127; i++) d->dnaSeq[i] = "ACGT"[Ri(&d->rng, 4)];
    d->dnaSeq[127] = 0;
}

static void DrawDna(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS * 2 - 4, horiz = w >= hh, i, N = 110;
    double L = (horiz ? w : hh) * 0.94, A = (horiz ? hh : w) * 0.30, turns = L / (A * 3.4);
    double cx = in.left + w / 2.0, cy = in.top + hh / 2.0;
    POINT p1[110], p2[110];
    double z1[110];
    if (A < 8) return;
    if (!horiz) { A = IMIN(A, w * 0.28); }
    for (i = 0; i < N; i++) {
        double s = i / (N - 1.0), ang = s * 2 * PI * turns + d->dnaPh, ax = (s - 0.5) * L;
        double o1 = sin(ang) * A, o2 = sin(ang + 2.4) * A;
        if (horiz) { p1[i].x = (LONG)(cx + ax); p1[i].y = (LONG)(cy + o1); p2[i].x = p1[i].x; p2[i].y = (LONG)(cy + o2); }
        else { p1[i].y = (LONG)(cy + ax); p1[i].x = (LONG)(cx + o1); p2[i].y = p1[i].y; p2[i].x = (LONG)(cx + o2); }
        z1[i] = cos(ang);
    }
    for (i = 0; i < N; i += 3) {
        int bp = d->dnaSeq[(i / 3 + (int)d->dnaScroll) % 127];
        SelectObject(h, z1[i] < -0.2 ? pGrid : (bp == 'A' || bp == 'T') ? pDim : pMid);
        Line(h, p1[i].x, p1[i].y, p2[i].x, p2[i].y);
    }
    for (i = 1; i < N; i++) {
        double phs = (i / (N - 1.0)) * 2 * PI * turns + d->dnaPh;
        SelectObject(h, cos(phs) > 0 ? pHi2 : pDim);
        Line(h, p1[i - 1].x, p1[i - 1].y, p1[i].x, p1[i].y);
        SelectObject(h, cos(phs + 2.4) > 0 ? pHi2 : pDim);
        Line(h, p2[i - 1].x, p2[i - 1].y, p2[i].x, p2[i].y);
    }
    for (i = 0; i < N; i += 9) {
        Box(h, p1[i].x - 2, p1[i].y - 2, p1[i].x + 3, p1[i].y + 3, bHi);
        Box(h, p2[i].x - 2, p2[i].y - 2, p2[i].x + 3, p2[i].y + 3, (i / 9) % 4 == 1 ? bAlert : bMid);
    }
    SelectObject(h, d->fS);
    {
        int maxc = w / d->cwS - 2, off = (int)d->dnaScroll, k, y = in.bottom - d->lhS * 2 - 2;
        int hl = (int)(fmod(d->t * 3, (double)maxc));
        for (k = 0; k < maxc; k++) {
            char c = d->dnaSeq[(off + k) % 127];
            COLORREF col = k == hl ? TH.white : (c == 'G' || c == 'C') ? TH.hi : TH.dim;
            if ((k + off) % 37 == 11) col = TH.alert;
            SetTextColor(h, col);
            TextOutA(h, in.left + k * d->cwS, y, &c, 1);
        }
        T(h, in.left, in.bottom - d->lhS, TH.mid, "LOCUS %02d.%05d  MATCH %5.1f%%  ALIGN %s", 1 + (int)d->dnaScroll % 22,
          (int)(d->dnaScroll * 131) % 99999, d->dnaMatch, fmod(d->t, 1.0) < 0.5 ? "RUNNING" : "");
    }
}

/* --------------------------------------------------------------------- ecg */
static double G(double p, double c, double wdt) { double x = (p - c) / wdt; return exp(-x * x); }
static double Pqrst(double p)
{
    return 0.12 * G(p, 0.12, 0.025) - 0.12 * G(p, 0.215, 0.008) + 1.0 * G(p, 0.235, 0.009) - 0.28 * G(p, 0.255, 0.009) + 0.28 * G(p, 0.46, 0.04);
}

static void UpdateEcg(Dash *d, double sdt)
{
    d->ecgAcc += sdt * 160;
    if (Rf(&d->rng) < sdt * 0.2) d->hrT = 62 + Rf(&d->rng) * 34;
    d->hr += (d->hrT - d->hr) * IMIN(1.0, sdt * 0.4);
    d->spo2 += ((96 + Rf(&d->rng) * 3) - d->spo2) * sdt * 0.2;
    d->temp += ((36.8 + Rf(&d->rng) * 0.6) - d->temp) * sdt * 0.05;
    d->bpS += ((112 + Rf(&d->rng) * 16) - d->bpS) * sdt * 0.1;
    d->bpD += ((70 + Rf(&d->rng) * 10) - d->bpD) * sdt * 0.1;
    if (d->beat > 0) d->beat -= sdt * 3;
    while (d->ecgAcc >= 1) {
        double dt1 = 1.0 / 160, p0 = fmod(d->hrPh, 1.0);
        d->ecgAcc -= 1;
        d->hrPh += dt1 * d->hr / 60.0;
        d->rsPh += dt1 * 0.25;
        if (p0 < 0.235 && fmod(d->hrPh, 1.0) >= 0.235) d->beat = 1;
        {
            double p = fmod(d->hrPh, 1.0), pl = fmod(d->hrPh - 0.15, 1.0);
            d->ecg[d->ecgI] = (float)(Pqrst(p) + (Rf(&d->rng) - 0.5) * 0.03);
            d->ple[d->ecgI] = (float)(G(pl, 0.35, 0.13) + 0.35 * G(pl, 0.62, 0.08));
            d->rsp[d->ecgI] = (float)(sin(d->rsPh * 2 * PI));
        }
        d->ecgI = (d->ecgI + 1) % ECGN;
    }
}

static void DrawEcg(HDC h, Dash *d, RECT in)
{
    static POINT pts[ECGN];
    int w = in.right - in.left, hh = in.bottom - in.top, tw = w * 64 / 100, rowH = hh / 3, r, i, n;
    const float *buf[3];
    const char *lbl[3] = { "ECG II", "PLETH", "RESP" };
    HPEN pens[3];
    double scale[3] = { 0.40, 0.36, 0.30 }, base[3] = { 0.62, 0.70, 0.5 };
    int gapI = d->ecgI;
    buf[0] = d->ecg; buf[1] = d->ple; buf[2] = d->rsp;
    pens[0] = pHi; pens[1] = pMid; pens[2] = pDim;
    SelectObject(h, d->fS);
    for (r = 0; r < 3; r++) {
        int y0 = in.top + r * rowH, x;
        SelectObject(h, pGrid);
        for (x = 0; x < tw; x += IMAX(8, tw / 24)) Line(h, in.left + x, y0 + 2, in.left + x, y0 + rowH - 2);
        Line(h, in.left, y0 + rowH - 1, in.left + tw, y0 + rowH - 1);
        T(h, in.left + 2, y0 + 2, r == 0 ? TH.accent : TH.mid, "%s", lbl[r]);
        SelectObject(h, r == 0 ? pGlow : pens[r]);
        for (int pass = 0; pass < (r == 0 ? 2 : 1); pass++) {
            if (pass == 1) SelectObject(h, pens[0]);
            n = 0;
            for (i = 0; i < ECGN; i++) {
                int idx = i;
                if (((idx - gapI + ECGN) % ECGN) < 12) { if (n > 1) Polyline(h, pts, n); n = 0; continue; }
                pts[n].x = in.left + (LONG)((double)i / (ECGN - 1) * (tw - 1));
                pts[n].y = y0 + (LONG)(rowH * (base[r] - buf[r][idx] * scale[r]));
                n++;
            }
            if (n > 1) Polyline(h, pts, n);
        }
    }
    {
        int x = in.left + tw + d->cwS * 2, y = in.top;
        int blink = d->beat > 0;
        SelectObject(h, d->fS);
        T(h, x, y, TH.mid, "HR  BPM");
        SelectObject(h, d->fL);
        T(h, x, y + d->lhS, TH.accent, "%3.0f", d->hr);
        if (blink) Box(h, x + d->cwL * 4, y + d->lhS + d->lhL / 3, x + d->cwL * 4 + d->lhL / 3, y + d->lhS + d->lhL * 2 / 3, bAlert);
        y += d->lhS + d->lhL + 4;
        SelectObject(h, d->fS);
        if (y + d->lhS * 2 < in.bottom) { T(h, x, y, TH.mid, "SpO2"); SelectObject(h, d->fM); T(h, x + d->cwS * 6, y - 2, TH.hi, "%2.0f%%", d->spo2); y += d->lhM + 4; }
        SelectObject(h, d->fS);
        if (y + d->lhS < in.bottom) { T(h, x, y, TH.mid, "NIBP %3.0f/%2.0f", d->bpS, d->bpD); y += d->lhS + 3; }
        if (y + d->lhS < in.bottom) { T(h, x, y, TH.mid, "TEMP %4.1f C", d->temp); y += d->lhS + 3; }
        if (y + d->lhS < in.bottom) { T(h, x, y, TH.mid, "RESP %2d /MIN", 14 + (int)(sin(d->t * 0.1) * 2)); y += d->lhS + 3; }
        if (y + d->lhS < in.bottom) { T(h, x, y, fmod(d->t, 1.4) < 0.7 ? TH.hi : TH.dim, "SUBJECT STABLE"); }
    }
}

/* ------------------------------------------------------------------- print */
static void NewPrint(Dash *d)
{
    int i;
    d->prSeed = Rnd(&d->rng);
    d->prT = 0;
    d->prSubj = Ri(&d->rng, 9000) + 1000;
    for (i = 0; i < 8; i++) { double a = Rf(&d->rng) * 2 * PI, r = 0.15 + Rf(&d->rng) * 0.7; d->prMx[i][0] = cos(a) * r * 0.8; d->prMx[i][1] = sin(a) * r; }
}

static void UpdatePrint(Dash *d, double sdt)
{
    d->prT += sdt;
    if (d->prT < 5 && Rf(&d->rng) < sdt * 25) d->prCand = Ri(&d->rng, 9999999);
    if (d->prT > 10) NewPrint(d);
}

static void DrawPrint(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, side = w > hh * 1.25;
    int ps = side ? IMIN(hh, w * 55 / 100) : IMIN(w, hh - d->lhS * 6);
    int pcx = side ? in.left + ps / 2 + 4 : in.left + w / 2, pcy = in.top + ps / 2 + 2;
    double rx = ps * 0.34, ry = ps * 0.46, scanF = IMIN(1.0, d->prT / 4.5);
    int scanY = (int)(pcy - ry + scanF * 2 * ry), k, a, sd, pass;
    unsigned s1 = d->prSeed;
    double ph1 = (s1 % 100) / 16.0, ph2 = ((s1 >> 8) % 100) / 16.0, cxo = ((s1 >> 16) % 40 - 20) / 100.0;
    POINT pts[100];
    if (ps < 40) return;
    for (pass = 0; pass < 2; pass++) {
        sd = SaveDC(h);
        if (pass == 0) IntersectClipRect(h, in.left, scanY, in.right, in.bottom);
        else IntersectClipRect(h, in.left, in.top, in.right, scanY);
        SelectObject(h, pass == 0 ? pDim : pHi);
        for (k = 1; k <= 24; k++) {
            double rk = k / 24.0;
            int n = 0;
            for (a = 0; a <= 90; a++) {
                double an = a * 2 * PI / 90, rr = rk * (1 + 0.10 * sin(2 * an + ph1) + 0.05 * sin(3 * an + ph2 + k * 0.25));
                double x = cxo * (1 - rk) + rr * cos(an + k * 0.06) * 0.95, y = rr * sin(an + k * 0.06) * (an > PI ? 1.25 : 0.9) - 0.12;
                unsigned hs = Hash3(k, a / 5, s1);
                if ((x / 0.98) * (x / 0.98) + (y / 1.0) * (y / 1.0) > 1 || hs % 9 == 0) { if (n > 1) Polyline(h, pts, n); n = 0; continue; }
                pts[n].x = (LONG)(pcx + x * rx * 1.2);
                pts[n].y = (LONG)(pcy + y * ry);
                n++;
            }
            if (n > 1) Polyline(h, pts, n);
        }
        RestoreDC(h, sd);
    }
    SelectObject(h, pDim);
    {
        int ex = (int)(rx * 1.2), ey = (int)ry;
        SelectObject(h, GetStockObject(NULL_BRUSH));
        Ellipse(h, pcx - ex - 4, pcy - ey - 4, pcx + ex + 4, pcy + ey + 4);
    }
    if (scanF < 1) {
        SelectObject(h, pRamp[15]); Line(h, pcx - (int)(rx * 1.3), scanY, pcx + (int)(rx * 1.3), scanY);
        SelectObject(h, pRamp[7]); Line(h, pcx - (int)(rx * 1.3), scanY - 3, pcx + (int)(rx * 1.3), scanY - 3);
    }
    SelectObject(h, d->fS);
    for (k = 0; k < 8; k++) {
        int x = pcx + (int)(d->prMx[k][0] * rx * 1.2), y = pcy + (int)(d->prMx[k][1] * ry);
        if (y > scanY) continue;
        Frame(h, x - 4, y - 4, x + 5, y + 5, d->prT > 5 ? pAlert : pMid);
        if (d->prT > 5) T(h, x + 7, y - d->lhS, TH.alert, "M%02d", k + 1);
    }
    {
        int x = side ? in.left + ps + d->cwS * 3 : in.left + 4, y = side ? in.top + 4 : in.top + ps + 6, lh = d->lhS + 2;
        double match = d->prT < 5 ? IMIN(99.2, d->prT * 17 + 3 * sin(d->t * 9)) : 99.2 + (d->prSeed % 7) / 10.0;
        T(h, x, y, TH.mid, "DATABASE  1,402,117 REC"); y += lh;
        T(h, x, y, TH.mid, "MINUTIAE  %d PTS", IMIN(8, (int)(d->prT * 2))); y += lh;
        if (d->prT < 5) { T(h, x, y, TH.hi, "CANDIDATE %07d", d->prCand); y += lh; }
        else { T(h, x, y, TH.hi, "SUBJECT   #%04d", d->prSubj); y += lh; }
        T(h, x, y, d->prT < 5 ? TH.hi : TH.accent, "MATCH     %5.1f%%", match); y += lh + 2;
        if (y + lh <= in.bottom) {
            int bw = IMIN(in.right - x - 4, d->cwS * 24);
            Box(h, x, y, x + bw, y + IMAX(4, d->lhS / 2), bGrid);
            Box(h, x, y, x + (int)(bw * match / 100), y + IMAX(4, d->lhS / 2), d->prT < 5 ? bMid : bAccent);
            y += lh;
        }
        if (y + lh <= in.bottom) T(h, x, y, d->prT < 5 ? TH.dim : (fmod(d->t, 0.6) < 0.4 ? TH.accent : TH.dim), d->prT < 5 ? "SEARCHING..." : "IDENTITY CONFIRMED");
    }
}

/* ------------------------------------------------------------------- table */
static const char *STATS[] = { "ACTIVE", "PENDING", "LOCKED", "ARCHIVED", "FLAGGED", "VERIFIED" };
static void NewRow(Dash *d, int i)
{
    _snprintf(d->tbId[i], sizeof d->tbId[i], "%c%c-%05d", 'A' + Ri(&d->rng, 26), 'A' + Ri(&d->rng, 26), Ri(&d->rng, 99999));
    d->tbId[i][sizeof d->tbId[i] - 1] = 0;
    d->tbName[i] = Ri(&d->rng, NCODES);
    d->tbStat[i] = Ri(&d->rng, 100) < 8 ? 4 : Ri(&d->rng, 6);
    if (d->tbStat[i] == 4 && Ri(&d->rng, 2)) d->tbStat[i] = 0;
    d->tbA[i] = Rf(&d->rng) * 160 - 80;
    d->tbB[i] = Rf(&d->rng) * 360 - 180;
    d->tbSig[i] = Rf(&d->rng) * 100;
}

static void UpdateTable(Dash *d, double sdt)
{
    d->tbScroll += sdt * 0.9;
    while (d->tbScroll >= 1) {
        d->tbScroll -= 1;
        NewRow(d, d->tbTop);
        d->tbTop = (d->tbTop + 1) % TROWS;
        d->tbHl = IMAX(0, d->tbHl - 1);
    }
    d->tbHlT -= sdt;
    if (d->tbHlT <= 0) { d->tbHl = 2 + Ri(&d->rng, 10); d->tbHlT = 0.8 + Rf(&d->rng) * 1.5; }
    if (Rf(&d->rng) < sdt * 4) d->tbSig[Ri(&d->rng, TROWS)] = Rf(&d->rng) * 100;
}

static void DrawTable(HDC h, Dash *d, RECT in)
{
    int lh = d->lhS + 3, w = in.right - in.left, cols = w / d->cwS, rows = (in.bottom - in.top) / lh, r, sd;
    int showLat = cols >= 60, showSig = cols >= 44, showName = cols >= 30;
    char line[160];
    SelectObject(h, d->fS);
    Box(h, in.left, in.top, in.right, in.top + lh, bGrid);
    _snprintf(line, sizeof line, " %-9s %s%s%s%s", "ID", showName ? "DESIGNATION " : "", "STATUS    ", showSig ? "SIG   " : "", showLat ? "LAT       LON" : "");
    line[159] = 0;
    T(h, in.left, in.top + 1, TH.hi, "%s", line);
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top + lh, in.right, in.bottom);
    for (r = 0; r <= rows; r++) {
        int idx = (d->tbTop + r) % TROWS, y = in.top + lh + r * lh - (int)(d->tbScroll * lh);
        int hl = r == d->tbHl;
        COLORREF c = hl ? TH.bg : (d->tbStat[idx] == 4 ? TH.alert : TH.mid);
        if (hl) Box(h, in.left, y - 1, in.right, y + lh - 1, bAccent);
        else if (r % 2) Box(h, in.left, y - 1, in.right, y + lh - 1, bPanel);
        _snprintf(line, sizeof line, " %-9s ", d->tbId[idx]);
        if (showName) { char nm[16]; _snprintf(nm, sizeof nm, "%-11s ", CODES[d->tbName[idx]]); nm[15] = 0; strcat(line, nm); }
        { char st[16]; _snprintf(st, sizeof st, "%-9s ", STATS[d->tbStat[idx]]); st[15] = 0; strcat(line, st); }
        if (showSig) { char sg[16]; _snprintf(sg, sizeof sg, "%5.1f ", d->tbSig[idx]); sg[15] = 0; strcat(line, sg); }
        if (showLat) { char ll[32]; _snprintf(ll, sizeof ll, "%+08.3f  %+09.3f", d->tbA[idx], d->tbB[idx]); ll[31] = 0; strcat(line, ll); }
        line[159] = 0;
        T(h, in.left, y, c, "%s", line);
    }
    RestoreDC(h, sd);
}

/* ----------------------------------------------------------------- spectro */
static void UpdateSpectro(Dash *d, double sdt)
{
    int k, i;
    for (k = 0; k < 5; k++) {
        d->spPv[k] += (Rf(&d->rng) - 0.5) * sdt * 0.6;
        if (d->spPv[k] > 0.15) d->spPv[k] = 0.15;
        if (d->spPv[k] < -0.15) d->spPv[k] = -0.15;
        d->spPk[k] += d->spPv[k] * sdt;
        if (d->spPk[k] < 0.05 || d->spPk[k] > 0.95) d->spPv[k] = -d->spPv[k];
    }
    d->spAcc += sdt * 18;
    while (d->spAcc >= 1) {
        d->spAcc -= 1;
        memmove(d->sp[1], d->sp[0], (SPH - 1) * SPW);
        for (i = 0; i < SPW; i++) {
            double f = i / (double)SPW, v = 0.12 + Rf(&d->rng) * 0.18;
            for (k = 0; k < 5; k++) {
                double x = (f - d->spPk[k]) / (0.012 + k * 0.006);
                v += (0.85 - k * 0.1) * exp(-x * x) * (0.7 + 0.3 * sin(d->t * (1 + k) + k));
                x = (f - d->spPk[k] * 0.5) / 0.01;
                v += 0.25 * exp(-x * x);
            }
            v = CLAMP01(v);
            d->sp[0][i] = (unsigned char)(v * 255);
            d->spNow[i] = (float)v;
        }
    }
}

static void DrawSpectro(HDC h, Dash *d, RECT in)
{
    static DWORD buf[SPH * SPW];
    static POINT pts[SPW];
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 2, topH = hh * 28 / 100, i;
    if (w < 40 || hh < 30) return;
    for (i = 0; i < SPH * SPW; i++) buf[i] = g_tpal[((unsigned char *)d->sp)[i]];
    Blit(h, buf, SPW, SPH, in.left, in.top + topH + 2, w, hh - topH - 2);
    SelectObject(h, pGrid);
    for (i = 1; i < 8; i++) Line(h, in.left + i * w / 8, in.top, in.left + i * w / 8, in.top + topH);
    Line(h, in.left, in.top + topH, in.right, in.top + topH);
    for (i = 0; i < SPW; i++) { pts[i].x = in.left + i * (w - 1) / (SPW - 1); pts[i].y = in.top + topH - (LONG)(d->spNow[i] * topH * 0.95); }
    SelectObject(h, pGlow); Polyline(h, pts, SPW);
    SelectObject(h, pHi); Polyline(h, pts, SPW);
    SelectObject(h, d->fS);
    for (i = 0; i <= 4; i++) {
        char b[16];
        _snprintf(b, sizeof b, "%d", 400 + i * 50); b[15] = 0;
        if (i == 4) TR(h, in.right, in.bottom - d->lhS, TH.dim, "600 MHZ");
        else T(h, in.left + i * w / 4, in.bottom - d->lhS, TH.dim, "%s", b);
    }
    T(h, in.right - d->cwS * 16, in.top + 2, TH.mid, "PEAK %6.2f", 400 + d->spPk[0] * 200);
}

/* ---------------------------------------------------------------- molecule */
/* Rotating ball-and-stick model that refolds every few seconds. Atoms are outlines filled
   with the panel colour so they hide the bonds behind them without adding light. */
static const char MO_EL[] = "CCCNCOCCSCNCCO";
static double MoRad(char e) { return e == 'H' ? 0.17 : e == 'S' ? 0.36 : e == 'C' ? 0.3 : 0.27; }

static void MoFold(Dash *d, float P[MOLN][3])
{
    /* backbone built bond by bond with a fixed bond angle and a chosen twist (dihedral):
       stretches of helix, extended strand and loose loop */
    double mx = 0, phi = 180, th = 109.5 * D2R;
    int i, k, left = 0, mode = 0;
    P[0][0] = 0; P[0][1] = 0; P[0][2] = 0;
    P[1][0] = 1; P[1][1] = 0; P[1][2] = 0;
    P[2][0] = (float)(1 - cos(th)); P[2][1] = (float)sin(th); P[2][2] = 0;
    for (i = 3; i < MOBB; i++) {
        double ab[3], bc[3], n[3], m[3], l, d2[3];
        if (left-- <= 0) { mode = Ri(&d->rng, 3); left = 4 + Ri(&d->rng, 5); }
        phi = mode == 0 ? 55 + (Rf(&d->rng) - 0.5) * 20 : mode == 1 ? 180 + (Rf(&d->rng) - 0.5) * 30 : (Ri(&d->rng, 3) - 1) * 120 + 180;
        for (k = 0; k < 3; k++) { ab[k] = P[i - 2][k] - P[i - 3][k]; bc[k] = P[i - 1][k] - P[i - 2][k]; }
        l = sqrt(bc[0] * bc[0] + bc[1] * bc[1] + bc[2] * bc[2]);
        for (k = 0; k < 3; k++) bc[k] /= l;
        n[0] = ab[1] * bc[2] - ab[2] * bc[1]; n[1] = ab[2] * bc[0] - ab[0] * bc[2]; n[2] = ab[0] * bc[1] - ab[1] * bc[0];
        l = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        for (k = 0; k < 3; k++) n[k] /= l;
        m[0] = n[1] * bc[2] - n[2] * bc[1]; m[1] = n[2] * bc[0] - n[0] * bc[2]; m[2] = n[0] * bc[1] - n[1] * bc[0];
        d2[0] = -cos(th); d2[1] = sin(th) * cos(phi * D2R); d2[2] = sin(th) * sin(phi * D2R);
        for (k = 0; k < 3; k++) P[i][k] = (float)(P[i - 1][k] + d2[0] * bc[k] + d2[1] * m[k] + d2[2] * n[k]);
    }
    for (i = MOBB; i < MOLN; i++) {
        int p = d->moPar[i];
        double r[3], pl;
        do { for (k = 0; k < 3; k++) r[k] = Rf(&d->rng) * 2 - 1; pl = sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); } while (pl < 0.2);
        for (k = 0; k < 3; k++) P[i][k] = (float)(P[p][k] + r[k] / pl * (d->moEl[i] == 'H' ? 0.7 : 0.95));
    }
    for (k = 0; k < 3; k++) {
        double c = 0;
        for (i = 0; i < MOLN; i++) c += P[i][k];
        c /= MOLN;
        for (i = 0; i < MOLN; i++) P[i][k] -= (float)c;
    }
    for (i = 0; i < MOLN; i++) { double r = sqrt(P[i][0] * P[i][0] + P[i][1] * P[i][1] + P[i][2] * P[i][2]); if (r > mx) mx = r; }
    for (i = 0; i < MOLN; i++) for (k = 0; k < 3; k++) P[i][k] = (float)(P[i][k] / mx);
}

static void InitMolecule(Dash *d)
{
    int i;
    for (i = 0; i < MOLN; i++) {
        if (i < MOBB) { d->moPar[i] = i - 1; d->moEl[i] = MO_EL[Ri(&d->rng, (int)sizeof MO_EL - 1)]; }
        else { d->moPar[i] = 1 + (i - MOBB) * (MOBB - 2) / (MOLN - MOBB); d->moEl[i] = "HHOHNS"[Ri(&d->rng, 6)]; }
    }
    MoFold(d, d->moP0);
    memcpy(d->moP1, d->moP0, sizeof d->moP0);
    d->moM = 1;
    d->moNext = 5;
    for (i = 0; i < 2; i++) d->moSite[i] = MOBB + Ri(&d->rng, MOLN - MOBB);
    d->moE = -300 - Rf(&d->rng) * 80;
}

static void UpdateMolecule(Dash *d, double sdt)
{
    d->moRot += sdt * 0.35;
    if (d->moM < 1) d->moM = IMIN(1.0, d->moM + sdt / 3.5);
    d->moNext -= sdt;
    if (d->moNext <= 0) {
        int i, k;
        double e = Smooth(d->moM);
        for (i = 0; i < MOLN; i++) for (k = 0; k < 3; k++) d->moP0[i][k] = (float)(d->moP0[i][k] + (d->moP1[i][k] - d->moP0[i][k]) * e);
        MoFold(d, d->moP1);
        d->moM = 0;
        d->moNext = 9 + Rf(&d->rng) * 4;
        d->moSite[0] = MOBB + Ri(&d->rng, MOLN - MOBB);
        d->moSite[1] = Ri(&d->rng, MOBB);
    }
    d->moE += ((-290 - 90 * Smooth(d->moM)) - d->moE) * sdt * 0.6;
}

static void DrawMolecule(HDC h, Dash *d, RECT in)
{
    static double sx[MOLN], sy[MOLN], sz[MOLN];
    static int ord[MOLN];
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS * 2 - 4, i, j, k;
    double cx = in.left + w / 2.0, cy = in.top + d->lhS + 2 + hh / 2.0, S = IMIN(w, hh) * 0.46, e = Smooth(d->moM);
    double cr = cos(d->moRot), sr = sin(d->moRot), ct = cos(0.35), st = sin(0.35);
    int blink = fmod(d->t, 0.9) < 0.55;
    if (S < 20) return;
    for (i = 0; i < MOLN; i++) {
        double x = d->moP0[i][0] + (d->moP1[i][0] - d->moP0[i][0]) * e;
        double y = d->moP0[i][1] + (d->moP1[i][1] - d->moP0[i][1]) * e;
        double z = d->moP0[i][2] + (d->moP1[i][2] - d->moP0[i][2]) * e;
        double x1 = x * cr + z * sr, z1 = -x * sr + z * cr, y2 = y * ct - z1 * st, z2 = y * st + z1 * ct, f = 3.5 / (3.5 + z2);
        sx[i] = cx + x1 * f * S; sy[i] = cy - y2 * f * S; sz[i] = z2;
        ord[i] = i;
    }
    for (i = 1; i < MOLN; i++) for (j = i; j > 0 && sz[ord[j]] > sz[ord[j - 1]]; j--) { k = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = k; }
    for (i = 1; i < MOLN; i++) {
        int p = d->moPar[i];
        if (p < 0) continue;
        SelectObject(h, (sz[i] + sz[p]) > 0 ? pGrid : pDim);
        Line(h, (int)sx[i], (int)sy[i], (int)sx[p], (int)sy[p]);
    }
    SelectObject(h, d->fS);
    for (k = 0; k < MOLN; k++) {
        int a = ord[k], r = IMAX(2, (int)(MoRad((char)d->moEl[a]) * S * 0.2 * 3.5 / (3.5 + sz[a])));
        Circle(h, (int)sx[a], (int)sy[a], r, sz[a] > 0.2 ? pDim : pMid, bPanel);
        if (r * 2 > d->lhS) { char c = (char)d->moEl[a]; SetTextColor(h, sz[a] > 0.2 ? TH.dim : TH.mid); TextOutA(h, (int)sx[a] - d->cwS / 2, (int)sy[a] - d->lhS / 2, &c, 1); }
    }
    if (d->moM >= 1)
        for (k = 0; k < 2; k++) {
            int a = d->moSite[k], r = IMAX(6, (int)(MoRad((char)d->moEl[a]) * S * 0.5));
            Circle(h, (int)sx[a], (int)sy[a], r, blink ? pAlert : pDim, NULL);
            T(h, (int)sx[a] + r + 3, (int)sy[a] - d->lhS, TH.alert, "SITE %c", 'A' + k);
        }
    T(h, in.left, in.top, TH.hi, "ATOMS %d  BONDS %d", MOLN, MOLN - 1);
    if (d->moM < 1) T(h, in.left, in.bottom - d->lhS, TH.hi, "REFOLDING %3d%%", (int)(d->moM * 100));
    else T(h, in.left, in.bottom - d->lhS, TH.mid, "ENERGY %7.1f KJ/MOL  RMSD %.2f A", d->moE, 1.1 + 0.4 * sin(d->t * 0.3));
}
