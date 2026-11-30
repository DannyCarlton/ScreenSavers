/* Engineering panels: accelerator ring, network graph, dials, sliders, trend chart, waveform, hex dump */

/* -------------------------------------------------------------------- ring */
static void UpdateRing(Dash *d, double sdt)
{
    double prev = WrapDeg((d->rgA1 - d->rgA2) / D2R);
    d->rgA1 = fmod(d->rgA1 + sdt * 1.25, 2 * PI);
    d->rgA2 = fmod(d->rgA2 - sdt * 0.95 + 2 * PI, 2 * PI);
    if (d->rgBurst > 0) d->rgBurst -= sdt * 1.2;
    {
        double now = WrapDeg((d->rgA1 - d->rgA2) / D2R);
        if (((prev < 0) != (now < 0)) && fabs(now) < 90) {
            d->rgBurst = 1;
            d->rgBa = d->rgA1;
            d->rgEv++;
            d->rgSeed = Rnd(&d->rng);
        }
    }
    d->rgE += ((6.5 + Rf(&d->rng) * 0.6) - d->rgE) * sdt * 0.3;
}

static void DrawRing(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, i, k;
    double rx = w * 0.40, ry, cx = in.left + w / 2.0, cy = in.top + hh * 0.56;
    POINT p[181];
    if (rx * 0.42 * 2 > hh * 0.62) rx = hh * 0.62 / 0.84;
    ry = rx * 0.42;
    if (rx < 30) return;
    /* floor grid */
    SelectObject(h, pGrid);
    for (k = -4; k <= 4; k++) {
        Line(h, (int)(cx + k * rx * 0.3), (int)(cy - ry * 1.3), (int)(cx + k * rx * 0.36), (int)(cy + ry * 1.3));
        Line(h, (int)(cx - rx * 1.2), (int)(cy + k * ry * 0.3), (int)(cx + rx * 1.2), (int)(cy + k * ry * 0.3));
    }
    /* two rings, back half dim, front half bright */
    for (k = 0; k < 2; k++) {
        double sc = k ? 0.9 : 1.0;
        for (i = 0; i <= 180; i++) { double a = i * 2 * PI / 180; p[i].x = (LONG)(cx + cos(a) * rx * sc); p[i].y = (LONG)(cy + sin(a) * ry * sc); }
        SelectObject(h, pDim); Polyline(h, p + 90, 91);
        SelectObject(h, pGlow); Polyline(h, p, 91);
        SelectObject(h, k ? pMid : pHi2); Polyline(h, p, 91);
    }
    /* magnets */
    for (i = 0; i < 16; i++) {
        double a = i * 2 * PI / 16;
        int x = (int)(cx + cos(a) * rx * 0.95), y = (int)(cy + sin(a) * ry * 0.95), s = IMAX(3, (int)(rx / 40));
        int front = sin(a) > 0;
        Box(h, x - s, y - s * 2, x + s, y + s, front ? bDim : bGrid);
        SelectObject(h, front ? pMid : pDim);
        Line(h, x, y - s * 2, x, y - s * 2 - (int)(ry * 0.25));
    }
    /* beams */
    for (k = 0; k < 2; k++) {
        double a0 = k ? d->rgA2 : d->rgA1, dir = k ? 1 : -1;
        for (i = 0; i < 14; i++) {
            double a = a0 + dir * i * 0.045;
            int x = (int)(cx + cos(a) * rx * 0.95), y = (int)(cy + sin(a) * ry * 0.95), s = i == 0 ? 3 : 2;
            Box(h, x - s, y - s, x + s, y + s, k ? bRamp[15 - i] : (i == 0 ? bAccent : bRamp[15 - i]));
        }
    }
    /* collision burst */
    if (d->rgBurst > 0) {
        int x = (int)(cx + cos(d->rgBa) * rx * 0.95), y = (int)(cy + sin(d->rgBa) * ry * 0.95);
        unsigned s = d->rgSeed;
        double e = 1 - d->rgBurst;
        for (i = 0; i < 26; i++) {
            double a = ((Hash3(i, 1, s) % 1000) / 1000.0) * 2 * PI, len = (20 + Hash3(i, 2, s) % 60) * (0.3 + e) * rx / 300;
            SelectObject(h, i % 5 == 0 ? pAlert : pRamp[(int)(d->rgBurst * 15)]);
            Line(h, x, y, x + (int)(cos(a) * len), y + (int)(sin(a) * len * 0.8));
        }
        Circle(h, x, y, (int)(e * rx * 0.25), pRamp[(int)(d->rgBurst * 14)], NULL);
    }
    SelectObject(h, d->fS);
    T(h, in.left + 6, in.top + 4, TH.hi, "BEAM ENERGY  %5.2f TEV", d->rgE);
    T(h, in.left + 6, in.top + 4 + d->lhS, TH.mid, "LUMINOSITY   %.2fE34", 1.8 + 0.3 * sin(d->t * 0.2));
    T(h, in.left + 6, in.top + 4 + d->lhS * 2, TH.mid, "MAGNET TEMP  %.2f K", 1.9 + 0.02 * sin(d->t));
    if (d->rgBurst > 0) T(h, in.left + 6, in.bottom - d->lhS - 4, TH.alert, "COLLISION EVENT #%06d", d->rgEv);
    else T(h, in.left + 6, in.bottom - d->lhS - 4, TH.dim, "EVENTS LOGGED %06d", d->rgEv);
    {
        char b[40];
        _snprintf(b, sizeof b, "VACUUM %.1fE-10 TORR", 1.1 + 0.2 * sin(d->t * 0.3)); b[39] = 0;
        TR(h, in.right - 6, in.bottom - d->lhS - 4, TH.mid, b);
    }
}

/* --------------------------------------------------------------------- net */
static void InitNet(Dash *d)
{
    int i;
    for (i = 0; i < NN; i++) { d->nx[i] = Rf(&d->rng); d->ny[i] = Rf(&d->rng); d->nvx[i] = d->nvy[i] = 0; }
    for (i = 0; i < NE; i++) {
        d->ea[i] = i < NN - 1 ? i + 1 : Ri(&d->rng, NN);
        d->eb[i] = i < NN - 1 ? Ri(&d->rng, i + 1) : Ri(&d->rng, NN);
        if (d->ea[i] == d->eb[i]) d->eb[i] = (d->eb[i] + 1) % NN;
        d->ep[i] = Rf(&d->rng);
        d->es[i] = 0.2 + Rf(&d->rng) * 0.5;
    }
    d->nAlert = Ri(&d->rng, NN);
}

static void UpdateNet(Dash *d, double sdt)
{
    int i, j;
    double dt = IMIN(sdt, 0.05);
    for (i = 0; i < NN; i++) {
        double fx = (0.5 - d->nx[i]) * 0.6, fy = (0.5 - d->ny[i]) * 0.6;
        for (j = 0; j < NN; j++) {
            double dx, dy, d2;
            if (i == j) continue;
            dx = d->nx[i] - d->nx[j]; dy = d->ny[i] - d->ny[j]; d2 = dx * dx + dy * dy + 0.002;
            fx += dx / d2 * 0.012; fy += dy / d2 * 0.012;
        }
        d->nvx[i] = (d->nvx[i] + fx * dt) * 0.96;
        d->nvy[i] = (d->nvy[i] + fy * dt) * 0.96;
    }
    for (i = 0; i < NE; i++) {
        int a = d->ea[i], b = d->eb[i];
        double dx = d->nx[b] - d->nx[a], dy = d->ny[b] - d->ny[a], l = sqrt(dx * dx + dy * dy) + 1e-6, f = (l - 0.22) * 1.2;
        d->nvx[a] += dx / l * f * dt; d->nvy[a] += dy / l * f * dt;
        d->nvx[b] -= dx / l * f * dt; d->nvy[b] -= dy / l * f * dt;
        d->ep[i] += sdt * d->es[i];
        if (d->ep[i] > 1) d->ep[i] -= 1;
    }
    for (i = 0; i < NN; i++) {
        d->nx[i] += d->nvx[i] * dt; d->ny[i] += d->nvy[i] * dt;
        if (d->nx[i] < 0.04) d->nx[i] = 0.04;
        if (d->nx[i] > 0.86) d->nx[i] = 0.86;
        if (d->ny[i] < 0.06) d->ny[i] = 0.06;
        if (d->ny[i] > 0.94) d->ny[i] = 0.94;
    }
    d->nT -= sdt;
    if (d->nT <= 0) {
        int e = NN - 1 + Ri(&d->rng, NE - NN + 1);
        if (e >= NE) e = NE - 1;
        d->ea[e] = Ri(&d->rng, NN);
        d->eb[e] = (d->ea[e] + 1 + Ri(&d->rng, NN - 1)) % NN;
        d->nAlert = Ri(&d->rng, NN);
        d->nvx[Ri(&d->rng, NN)] += (Rf(&d->rng) - 0.5) * 0.6;
        d->nT = 4 + Rf(&d->rng) * 4;
    }
}

static void DrawNet(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS * 2, i, deg[NN];
    int blink = fmod(d->t, 0.7) < 0.45;
#define NXP(i) (in.left + (int)(d->nx[i] * w))
#define NYP(i) (in.top + d->lhS + (int)(d->ny[i] * hh))
    memset(deg, 0, sizeof deg);
    for (i = 0; i < NE; i++) {
        int a = d->ea[i], b = d->eb[i], hot = a == d->nAlert || b == d->nAlert;
        deg[a]++; deg[b]++;
        SelectObject(h, hot ? pAlert : pDim);
        Line(h, NXP(a), NYP(a), NXP(b), NYP(b));
        {
            int x = NXP(a) + (int)((NXP(b) - NXP(a)) * d->ep[i]), y = NYP(a) + (int)((NYP(b) - NYP(a)) * d->ep[i]);
            Box(h, x - 2, y - 2, x + 2, y + 2, hot ? bAlert : bHi);
        }
    }
    SelectObject(h, d->fS);
    for (i = 0; i < NN; i++) {
        int r = 3 + deg[i] * 2 * d->lhS / 16, x = NXP(i), y = NYP(i), al = i == d->nAlert;
        if (r > d->lhS) r = d->lhS;
        Circle(h, x, y, r, al && blink ? pAlert2 : pHi, bPanel);
        if (deg[i] >= 4) Circle(h, x, y, r / 2, NULL, bMid);
        if (al) Circle(h, x, y, r + 4 + (int)(fmod(d->t, 1.0) * 10), pAlert, NULL);
        T(h, x + r + 3, y - d->lhS / 2, al ? TH.alert : TH.mid, "10.%d.%d.%d", 4 + i % 3, (i * 37) % 255, (i * 91) % 255);
    }
    T(h, in.left + 4, in.top, TH.hi, "NODES %d  LINKS %d", NN, NE);
    T(h, in.left + 4, in.bottom - d->lhS, blink ? TH.alert : TH.dim, "INTRUSION SUSPECTED: NODE 10.%d.%d.%d",
      4 + d->nAlert % 3, (d->nAlert * 37) % 255, (d->nAlert * 91) % 255);
#undef NXP
#undef NYP
}

/* ------------------------------------------------------------------- dials */
static const char *DIAL_LBL[NDIAL] = { "FIELD A", "FIELD B", "CORE TEMP", "FLUX", "PRESSURE", "COHERENCE", "OUTPUT", "DAMPING" };
static void UpdateDials(Dash *d, double sdt)
{
    int i;
    for (i = 0; i < NDIAL; i++) {
        if (Rf(&d->rng) < sdt * 0.5) d->dtg[i] = Rf(&d->rng) < 0.12 ? 0.88 + Rf(&d->rng) * 0.1 : 0.2 + Rf(&d->rng) * 0.6;
        d->dv[i] += (d->dtg[i] - d->dv[i]) * IMIN(1.0, sdt * 1.5) + (Rf(&d->rng) - 0.5) * sdt * 0.08;
        d->dv[i] = CLAMP01(d->dv[i]);
    }
}

static void DrawDials(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, cols = 1, rows = 1, best = 0, n, i, c, r;
    double bestS = 0;
    for (r = 1; r <= 3; r++)
        for (c = 1; c <= NDIAL; c++) {
            double s;
            if (r * c > NDIAL) continue;
            s = IMIN((double)w / c, (double)hh / r * 0.95);
            if (s < d->lhS * 9) continue;
            if (r * c > best || (r * c == best && s > bestS)) { bestS = s; best = r * c; cols = c; rows = r; }
        }
    if (!best) { best = 1; cols = rows = 1; bestS = IMIN((double)w, hh * 0.95); }
    n = cols * rows;
    for (i = 0; i < n; i++) {
        int cx = in.left + (i % cols) * w / cols + w / cols / 2, cy = in.top + (i / cols) * hh / rows + hh / rows / 2 - d->lhS / 2;
        int rad = (int)(bestS * 0.34);
        double v = d->dv[i], a1 = -135 + 270 * v;
        int k, red = v > 0.85;
        char b[16];
        if (rad < 10) continue;
        SelectObject(h, d->pThG); ArcLine(h, cx, cy, rad, -135, 135);
        SelectObject(h, red ? d->pThA : d->pThM); ArcLine(h, cx, cy, rad, -135, a1);
        SelectObject(h, pDim);
        for (k = 0; k <= 10; k++) {
            double a = (-135 + k * 27) * D2R;
            int l = k % 5 == 0 ? rad / 5 : rad / 9;
            Line(h, cx + (int)(sin(a) * (rad - rad / 5 - 2)), cy - (int)(cos(a) * (rad - rad / 5 - 2)),
                 cx + (int)(sin(a) * (rad - rad / 5 - 2 - l)), cy - (int)(cos(a) * (rad - rad / 5 - 2 - l)));
        }
        SelectObject(h, red ? pAlert : pHi);
        Line(h, cx, cy, cx + (int)(sin(a1 * D2R) * rad * 0.62), cy - (int)(cos(a1 * D2R) * rad * 0.62));
        Circle(h, cx, cy, 3, NULL, red ? bAlert : bHi);
        SelectObject(h, d->fM);
        _snprintf(b, sizeof b, "%3d", (int)(v * 100)); b[15] = 0;
        TC(h, cx, cy + rad / 4, red ? TH.alert : TH.white, b);
        SelectObject(h, d->fS);
        TC(h, cx, cy + rad + 2, TH.mid, DIAL_LBL[i]);
    }
}

/* ----------------------------------------------------------------- sliders */
static void UpdateSliders(Dash *d, double sdt)
{
    int i;
    for (i = 0; i < NSLD; i++) {
        if (Rf(&d->rng) < sdt * 0.15) d->stg[i] = Rf(&d->rng);
        d->sv[i] += (d->stg[i] - d->sv[i]) * IMIN(1.0, sdt * (i == d->sAct ? 3.0 : 0.6));
    }
    d->sActT -= sdt;
    if (d->sActT <= 0) { d->sAct = Ri(&d->rng, 12); d->stg[d->sAct] = Rf(&d->rng); d->sActT = 1.5 + Rf(&d->rng) * 2; }
}

static void DrawSliders(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, lh = (int)(d->lhS * 1.9), ncol = w > d->cwS * 70 ? 2 : 1, rows = (in.bottom - in.top) / lh, c, r;
    int colW = w / ncol;
    SelectObject(h, d->fS);
    for (c = 0; c < ncol; c++)
        for (r = 0; r < rows && r + c * rows < NSLD; r++) {
            int i = r + c * rows, x = in.left + c * colW, y = in.top + r * lh + lh / 2, act = i == d->sAct;
            int tx0 = x + d->cwS * 11, tx1 = x + colW - d->cwS * 9, kx = tx0 + (int)((tx1 - tx0) * d->sv[i]), ks = IMAX(4, d->lhS / 2);
            char b[16];
            Circle(h, x + ks, y, ks - 1, pMid, (i % 3 == 0 || act) ? (act ? bAccent : bMid) : NULL);
            T(h, x + ks * 2 + 4, y - d->lhS / 2, act ? TH.white : TH.mid, "%c%c-%02d", 'A' + i % 6, 'K' + i % 9, i);
            if (tx1 - tx0 < 20) continue;
            Box(h, tx0, y - 1, tx1, y + 2, bGrid);
            Box(h, tx0, y - 1, kx, y + 2, act ? bHi : bDim);
            {
                int k;
                SelectObject(h, pGrid);
                for (k = 0; k <= 10; k++) Line(h, tx0 + (tx1 - tx0) * k / 10, y + 4, tx0 + (tx1 - tx0) * k / 10, y + 7);
            }
            Box(h, kx - ks / 2, y - ks, kx + ks / 2 + 1, y + ks + 1, act && fmod(d->t, 0.5) < 0.3 ? bAccent : bHi);
            _snprintf(b, sizeof b, "%6.2f", d->sv[i] * 100); b[15] = 0;
            TR(h, x + colW - d->cwS, y - d->lhS / 2, act ? TH.accent : TH.hi, b);
        }
}

/* ------------------------------------------------------------------- chart */
static void UpdateChart(Dash *d, double sdt)
{
    d->chAcc += sdt * 7;
    while (d->chAcc >= 1) {
        int k, p = (d->chHead + CHN - 1) % CHN;
        d->chAcc -= 1;
        for (k = 0; k < 3; k++) {
            double v = d->ch[k][p] + (Rf(&d->rng) - 0.5) * 0.09 + (0.5 - d->ch[k][p]) * 0.03;
            if (Rf(&d->rng) < 0.01) v += (Rf(&d->rng) - 0.3) * 0.4;
            d->ch[k][d->chHead] = (float)(0.05 + CLAMP01((v - 0.05) / 0.9) * 0.9);
        }
        d->chHead = (d->chHead + 1) % CHN;
    }
}

static void DrawChart(HDC h, Dash *d, RECT in)
{
    POINT pts[CHN + 2];
    int lw = d->cwS * 6, w = in.right - in.left - lw, hh = in.bottom - in.top - d->lhS - 4, x0 = in.left + lw, k, i;
    double fr = d->chAcc;
    HPEN pens[3];
    const char *nm[3] = { "OUTPUT", "DEMAND", "RESERVE" };
    if (w < 40 || hh < 30) return;
    pens[0] = pHi; pens[1] = pMid; pens[2] = pAlert;
    SelectObject(h, d->fS);
    SelectObject(h, pGrid);
    for (i = 0; i <= 4; i++) {
        int y = in.top + d->lhS + 4 + hh * i / 4;
        Line(h, x0, y, x0 + w, y);
        T(h, in.left, y - d->lhS / 2, TH.dim, "%4d", (4 - i) * 250);
    }
    for (i = 0; i <= 8; i++) Line(h, x0 + w * i / 8, in.top + d->lhS + 4, x0 + w * i / 8, in.top + d->lhS + 4 + hh);
    for (k = 2; k >= 0; k--) {
        int n = 0;
        for (i = 0; i < CHN; i++) {
            int idx = (d->chHead + i) % CHN;
            pts[n].x = x0 + (LONG)((i - fr) * w / (CHN - 2));
            pts[n].y = in.top + d->lhS + 4 + (LONG)((1 - d->ch[k][idx]) * hh);
            n++;
        }
        if (k == 0) {
            pts[n].x = pts[n - 1].x; pts[n].y = in.top + d->lhS + 4 + hh; n++;
            pts[n].x = pts[0].x; pts[n].y = in.top + d->lhS + 4 + hh; n++;
            {
                int sd = SaveDC(h);
                IntersectClipRect(h, x0, in.top, x0 + w, in.bottom);
                SelectObject(h, GetStockObject(NULL_PEN));
                SelectObject(h, bDisk);
                Polygon(h, pts, n);
                SelectObject(h, pGlow); Polyline(h, pts, n - 2);
                SelectObject(h, pens[k]); Polyline(h, pts, n - 2);
                RestoreDC(h, sd);
            }
        } else {
            int sd = SaveDC(h);
            IntersectClipRect(h, x0, in.top, x0 + w, in.bottom);
            SelectObject(h, pens[k]);
            Polyline(h, pts, n);
            RestoreDC(h, sd);
        }
        {
            int y = in.top + d->lhS + 4 + (int)((1 - d->ch[k][(d->chHead + CHN - 1) % CHN]) * hh);
            Box(h, x0 + w - 3, y - 3, x0 + w + 3, y + 3, k == 2 ? bAlert : k ? bMid : bHi);
        }
    }
    for (k = 0; k < 3; k++) {
        int x = x0 + k * d->cwS * 12;
        Box(h, x, in.top + d->lhS / 2, x + d->cwS * 2, in.top + d->lhS / 2 + 3, k == 2 ? bAlert : k ? bMid : bHi);
        T(h, x + d->cwS * 3, in.top, TH.mid, "%s", nm[k]);
    }
    T(h, x0, in.bottom - d->lhS, TH.dim, "T-%03ds", CHN / 7);
    TR(h, x0 + w, in.bottom - d->lhS, TH.dim, "NOW");
}

/* -------------------------------------------------------------------- wave */
static void DrawWave(HDC h, Dash *d, RECT in)
{
    static POINT pts[1400];
    int w = in.right - in.left, hh = in.bottom - in.top, i, n;
    double cy = in.top + hh / 2.0;
    if (w < 20 || hh < 20) return;
    SelectObject(h, pGrid);
    for (i = 1; i < 10; i++) Line(h, in.left + i * w / 10, in.top, in.left + i * w / 10, in.bottom);
    for (i = 1; i < 4; i++) Line(h, in.left, in.top + i * hh / 4, in.right, in.top + i * hh / 4);
    n = IMIN(1400, w / 2 + 1);
    {
        double env = 0.65 + 0.35 * sin(d->wPh[2]);
        for (i = 0; i < n; i++) {
            double f = i / (double)(n - 1);
            double v = 0.5 * sin(f * PI * 2 * 3 + d->wPh[0]) + 0.28 * sin(f * PI * 2 * 7.3 + d->wPh[1]) + 0.14 * (Rf(&d->rng) - 0.5);
            pts[i].x = in.left + (int)(f * (w - 1));
            pts[i].y = (int)(cy - v * env * hh * 0.42);
        }
        SelectObject(h, pGlow); Polyline(h, pts, n);
        SelectObject(h, pHi); Polyline(h, pts, n);
    }
    for (i = 0; i < n; i++) {
        double f = i / (double)(n - 1);
        double v = 0.35 * sin(f * PI * 2 * 11 - d->wPh[3] * 3) * sin(f * PI * 2 * 0.9 + d->wPh[1]);
        pts[i].y = (int)(cy + hh * 0.18 - v * hh * 0.4);
    }
    SelectObject(h, pDim); Polyline(h, pts, n);
    SelectObject(h, d->fS);
    T(h, in.left + 4, in.top + 2, TH.hi, "CH-A %7.3f MHZ", 412.5 + sin(d->wPh[2]) * 3.2);
    T(h, in.left + 4, in.top + 2 + d->lhS, TH.dim, "CH-B %7.3f MHZ", 118.0 + cos(d->wPh[3]) * 1.7);
}

/* --------------------------------------------------------------------- hex */
static void UpdateHex(Dash *d, double sdt)
{
    int i, n = (int)(sdt * 70) + (Rf(&d->rng) < sdt * 70 - (int)(sdt * 70) ? 1 : 0);
    for (i = 0; i < n; i++) { int k = Ri(&d->rng, HEXN); d->hexB[k] = (unsigned char)Ri(&d->rng, 256); d->hexAge[k] = 255; }
    for (i = 0; i < HEXN; i++) { int a = d->hexAge[i] - (int)(sdt * 300) - 1; d->hexAge[i] = (unsigned char)(a < 0 ? 0 : a); }
    d->hexShift += sdt;
    if (d->hexShift > 1.4 && d->hexBpr > 0) {
        d->hexShift = 0;
        memmove(d->hexB, d->hexB + d->hexBpr, HEXN - d->hexBpr);
        memmove(d->hexAge, d->hexAge + d->hexBpr, HEXN - d->hexBpr);
        for (i = HEXN - d->hexBpr; i < HEXN; i++) { d->hexB[i] = (unsigned char)Ri(&d->rng, 256); d->hexAge[i] = 160; }
        d->hexAddr = (d->hexAddr + d->hexBpr) & 0xFFFF;
    }
}

static void DrawHex(HDC h, Dash *d, RECT in)
{
    int lh = d->lhS + 1, cols = (in.right - in.left) / d->cwS, rows = (in.bottom - in.top) / lh;
    int bpr = (cols - 8) / 4, rr, b;
    if (bpr > 16) bpr = 16;
    if (bpr < 2) return;
    d->hexBpr = bpr;
    SelectObject(h, d->fS);
    for (rr = 0; rr < rows && (rr + 1) * bpr <= HEXN; rr++) {
        int y = in.top + rr * lh;
        char asc[20];
        T(h, in.left, y, TH.dim, "%04X:", (d->hexAddr + rr * bpr) & 0xFFFF);
        for (b = 0; b < bpr; b++) {
            int k = rr * bpr + b;
            unsigned char v = d->hexB[k];
            T(h, in.left + (6 + b * 3) * d->cwS, y, Mix(TH.mid, TH.white, d->hexAge[k] / 255.0), "%02X", v);
            asc[b] = (v >= 48 && v < 91) ? (char)v : '.';
        }
        asc[bpr] = 0;
        T(h, in.left + (7 + bpr * 3) * d->cwS, y, TH.dim, "%s", asc);
    }
}
