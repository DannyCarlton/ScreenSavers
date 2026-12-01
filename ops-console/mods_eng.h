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

/* ----------------------------------------------------------- code cracker */
/* An access code locks in one character at a time while the rest keep cycling. */
#define CK_LEN 12
#define CK_DONE 13.0
#define CK_CYCLE 17.0

static void NewCode(Dash *d)
{
    static const char AL[] = "ABCDEFGHJKLMNPQRSTUVWXYZ0123456789";
    int i, j;
    double tmp;
    d->ckT = 0;
    for (i = 0; i < CK_LEN; i++) {
        d->ckCode[i] = AL[Ri(&d->rng, (int)sizeof AL - 1)];
        d->ckLt[i] = 0.8 + Rf(&d->rng) * (CK_DONE - 1.2);
    }
    d->ckLt[Ri(&d->rng, CK_LEN)] = CK_DONE - 0.1;
    for (i = 0; i < CK_LEN; i++) for (j = i + 1; j < CK_LEN; j++) if (d->ckLt[j] < d->ckLt[i] && Ri(&d->rng, 3) == 0) { tmp = d->ckLt[i]; d->ckLt[i] = d->ckLt[j]; d->ckLt[j] = tmp; }
    d->ckSeed = Rnd(&d->rng);
}

static void UpdateCrack(Dash *d, double sdt)
{
    d->ckT += sdt;
    if (d->ckT >= CK_CYCLE) NewCode(d);
}

static void DrawCrack(HDC h, Dash *d, RECT in)
{
    static const char AL[] = "ABCDEFGHJKLMNPQRSTUVWXYZ0123456789";
    int w = in.right - in.left, hh = in.bottom - in.top, i, nl = 0, gap, cs, x0, y0, big;
    double t = d->ckT;
    for (i = 0; i < CK_LEN; i++) if (t >= d->ckLt[i]) nl++;
    big = w >= (d->cwL + 8) * (CK_LEN + 2) + 16 && hh > d->lhL * 4;
    cs = big ? IMAX(d->cwL, d->lhL * 3 / 4) + 6 : d->cwM + 6;
    gap = cs / 2;
    x0 = in.left + (w - (cs * CK_LEN + gap * 2)) / 2;
    y0 = in.top + IMAX(2, (hh - (cs * 13 / 10) - d->lhS * 3) * 2 / 5);
    SelectObject(h, d->fS);
    {
        /* intercepted ciphertext above the code */
        int y = in.top, r = 0, cols = IMAX(1, (cs * CK_LEN + gap * 2) / (d->cwS * 5));
        if (y0 - in.top > d->lhS * 3) { T(h, x0, y, TH.mid, "CIPHERTEXT"); y += d->lhS + 2; }
        for (; y + d->lhS < y0 - d->lhS / 2; y += d->lhS, r++) {
            char line[200];
            int c, p = 0;
            for (c = 0; c < cols && p < 190; c++) p += _snprintf(line + p, sizeof line - p, "%04X ", Hash3(r, c, d->ckSeed) & 0xFFFF);
            line[sizeof line - 1] = 0;
            T(h, x0, y, (r * 3 + nl) % 11 == 0 ? TH.mid : TH.dim, "%s", line);
        }
    }
    SelectObject(h, big ? d->fL : d->fM);
    for (i = 0; i < CK_LEN; i++) {
        int x = x0 + i * cs + (i / 4) * gap, lk = t >= d->ckLt[i], fresh = lk && t - d->ckLt[i] < 0.4;
        char c = lk ? d->ckCode[i] : AL[Ri(&d->rng, (int)sizeof AL - 1)];
        Frame(h, x + 1, y0, x + cs - 2, y0 + cs * 13 / 10, fresh ? pHi : lk ? pMid : pGrid);
        SetTextColor(h, fresh ? TH.white : lk ? TH.hi : TH.dim);
        TextOutA(h, x + (cs - (big ? d->cwL : d->cwM)) / 2, y0 + (cs * 13 / 10 - (big ? d->lhL : d->lhM)) / 2, &c, 1);
    }
    SelectObject(h, d->fS);
    {
        int y = y0 + cs * 13 / 10 + d->lhS / 2, bw = cs * CK_LEN + gap * 2, k;
        double f = IMIN(1.0, t / CK_DONE);
        Frame(h, x0, y, x0 + bw, y + IMAX(4, d->lhS / 2), pDim);
        Box(h, x0 + 2, y + 2, x0 + 2 + (int)((bw - 4) * f), y + IMAX(4, d->lhS / 2) - 2, bDim);
        y += d->lhS;
        if (t < CK_DONE) T(h, x0, y, TH.mid, "LOCKED %2d/%d  RATE %.2fE+09 KEYS/S", nl, CK_LEN, 3.1 + sin(d->t * 2.3) * 0.4);
        else T(h, x0, y, fmod(d->t, 0.6) < 0.4 ? TH.accent : TH.dim, "ACCESS CODE ACQUIRED");
        y += d->lhS + 4;
        for (k = 0; k < 12 && y + d->lhS <= in.bottom; k++, y += d->lhS) {
            unsigned hs = Hash3((int)(d->t * 12), k, d->ckSeed), h2 = Hash3(k, (int)(d->t * 12), hs);
            if (t < CK_DONE) T(h, x0, y, TH.dim, "TRY %08X%08X  %s", hs, h2, (hs & 7) == 0 ? "PARTIAL" : "REJECT");
        }
    }
}

/* ------------------------------------------------------------------ sonar */
/* Passive sonar bearing-time waterfall: noise speckle plus contact traces that drift in
   bearing, drawn as thin lines over a sparse field of dots. */
#define SO_N 6
#define SO_ROWDT 0.45

static void NewContact(Dash *d, int k)
{
    d->soB0[k] = Rf(&d->rng) * 360;
    d->soDr[k] = (Rf(&d->rng) - 0.5) * 0.5;
    d->soStart[k] = d->soT;
    d->soStr[k] = 0.5 + Rf(&d->rng) * 0.5;
    d->soCls[k] = Ri(&d->rng, 4);
    d->soId[k] = ++d->soSerial;
}

static void InitSonar(Dash *d)
{
    int k;
    d->soT = 200;
    for (k = 0; k < SO_N; k++) { NewContact(d, k); d->soStart[k] -= 20 + Rf(&d->rng) * 60; }
    d->soNext = 15;
}

static void UpdateSonar(Dash *d, double sdt)
{
    d->soT += sdt;
    d->soNext -= sdt;
    if (d->soNext <= 0) {
        int k, old = 0;
        for (k = 1; k < SO_N; k++) if (d->soStart[k] < d->soStart[old]) old = k;
        NewContact(d, old);
        d->soNext = 12 + Rf(&d->rng) * 10;
    }
}

static double SonarBrg(Dash *d, int k, double tau) { return fmod(d->soB0[k] + d->soDr[k] * (tau - d->soStart[k]) + 4 * sin(tau * 0.05 + k) + 720.0, 360.0); }

static void DrawSonar(HDC h, Dash *d, RECT in)
{
    static const char *CLS[4] = { "SUBMERGED", "SURFACE", "BIOLOGIC", "UNKNOWN" };
    static POINT pts[400];
    int w = in.right - in.left, hh = in.bottom - in.top, colW = d->cwS * 24, wide = w - colW > hh * 0.9;
    int aw = wide ? w - colW : w, top = in.top + d->lhS + 4, bot = in.bottom - (wide ? 0 : d->lhS + 4), ah = bot - top;
    int rows, nb, r, b, k, sd, rowH;
    long a0;
    double frac;
    if (aw < 60 || ah < 30) return;
    rowH = IMAX(3, d->lhS / 3);
    rows = ah / rowH + 1;
    nb = IMIN(360, aw / 3);
    a0 = (long)floor(d->soT / SO_ROWDT);
    frac = fmod(d->soT, SO_ROWDT) / SO_ROWDT;
    SelectObject(h, d->fS);
    for (k = 0; k < 360; k += 30) {
        int x = in.left + k * aw / 360;
        char lb[8];
        _snprintf(lb, sizeof lb, "%03d", k); lb[7] = 0;
        if (aw > d->cwS * 48 || k % 60 == 0) T(h, x, in.top, TH.dim, "%s", lb);
    }
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, top, in.left + aw, bot);
    SelectObject(h, pGrid);
    for (k = 30; k < 360; k += 30) Line(h, in.left + k * aw / 360, top, in.left + k * aw / 360, bot);
    for (r = 0; r <= rows; r++) {
        long A = a0 - r;
        int y = top + (int)((r + frac) * rowH);
        for (b = 0; b < nb; b++) {
            unsigned hs = Hash3((int)A, b, 0x51AB1Eu);
            if (hs % 9 == 0) { int x = in.left + b * aw / nb; Box(h, x, y, x + 2, y + 1, (hs >> 8) % 7 == 0 ? bDim : bGrid); }
        }
    }
    for (k = 0; k < SO_N; k++) {
        int n = 0;
        double prev = -1;
        SelectObject(h, d->soStr[k] > 0.8 ? pMid : pDim);
        for (r = 0; r <= rows && n < 400; r++) {
            double tau = (a0 - r) * SO_ROWDT, br;
            if (tau < d->soStart[k]) break;
            br = SonarBrg(d, k, tau);
            if (prev >= 0 && fabs(br - prev) > 180) { if (n > 1) Polyline(h, pts, n); n = 0; }
            pts[n].x = in.left + (LONG)(br / 360 * aw);
            pts[n].y = top + (LONG)((r + frac) * rowH);
            n++;
            prev = br;
        }
        if (n > 1) Polyline(h, pts, n);
    }
    RestoreDC(h, sd);
    Frame(h, in.left, top, in.left + aw, bot, pDim);
    if (wide) {
        int x = in.right - colW + d->cwS * 2, y = in.top, lh = d->lhS + 2;
        SelectObject(h, pGrid);
        Line(h, in.right - colW + d->cwS / 2, in.top, in.right - colW + d->cwS / 2, in.bottom);
        T(h, x, y, TH.hi, "CONTACTS"); y += lh + 2;
        for (k = 0; k < SO_N && y + lh * 2 <= in.bottom; k++) {
            int fresh = d->soT - d->soStart[k] < 6;
            T(h, x, y, fresh && fmod(d->t, 0.8) < 0.5 ? TH.alert : TH.hi, "S-%d  BRG %03d", d->soId[k], (int)SonarBrg(d, k, d->soT)); y += lh;
            T(h, x, y, TH.dim, "  %s  %2dDB", CLS[d->soCls[k]], 6 + (int)(d->soStr[k] * 14)); y += lh + 3;
        }
    } else T(h, in.left, in.bottom - d->lhS, TH.mid, "S-%d BRG %03d  %s", d->soId[0], (int)SonarBrg(d, 0, d->soT), CLS[d->soCls[0]]);
}

/* ---------------------------------------------------------- damage control */
/* Side-profile vessel schematic split into numbered sections; sections get damaged,
   are repaired and come back online. */
#define DM_SEC 10
static const char *DM_FAULT[] = { "HULL BREACH", "FIRE", "POWER LOSS", "COOLANT LEAK", "PRESSURE DROP", "CONDUIT FAULT" };
#define NDMF ((int)(sizeof DM_FAULT / sizeof *DM_FAULT))

static void UpdateDamage(Dash *d, double sdt)
{
    int i, bad = 0;
    for (i = 0; i < DM_SEC; i++) {
        if (d->dmS[i] == 0) continue;
        bad++;
        d->dmT[i] += sdt;
        if (d->dmS[i] == 1 && d->dmT[i] > 6 + (i % 3)) { d->dmS[i] = 2; d->dmT[i] = 0; }
        else if (d->dmS[i] == 2 && d->dmT[i] > 7) { d->dmS[i] = 0; d->dmT[i] = 0; }
    }
    d->dmNext -= sdt;
    if (d->dmNext <= 0 && bad < 3) {
        i = Ri(&d->rng, DM_SEC);
        if (d->dmS[i] == 0) { d->dmS[i] = 1; d->dmT[i] = 0; d->dmF[i] = (unsigned char)Ri(&d->rng, NDMF); }
        d->dmNext = 3 + Rf(&d->rng) * 4;
    }
}

static double DmHalf(double x)
{
    double hh = 0.2;
    if (x > 0.84) hh *= sqrt(IMAX(0.0, (1 - x) / 0.16));
    if (x < 0.07) hh *= sqrt(IMAX(0.0, x / 0.07));
    return hh;
}

/* one view of the vessel: 0 = side profile, 1 = deck plan from above */
static int DmView(HDC h, Dash *d, int L, int Tp, int sw, int shh, int view, int blink)
{
    static POINT pts[130];
    double cy = view ? 0.5 : 0.58, lo = view ? 1.0 : 0.8;
    int i, k, n, integ = 100;
#define SX(x) (L + (int)((x) * sw))
#define SY(y) (Tp + (int)((y) * shh))
    for (i = 0, n = 0; i <= 60; i++) { double x = i / 60.0; pts[n].x = SX(x); pts[n].y = SY(cy - DmHalf(x)); n++; }
    for (i = 60; i >= 0; i--) { double x = i / 60.0; pts[n].x = SX(x); pts[n].y = SY(cy + DmHalf(x) * lo); n++; }
    pts[n++] = pts[0];
    SelectObject(h, pDim);
    Polyline(h, pts, n);
    if (!view) {
        /* conning tower and stern fins */
        Line(h, SX(0.5), SY(0.38), SX(0.53), SY(0.14)); LineTo(h, SX(0.63), SY(0.14)); LineTo(h, SX(0.66), SY(0.38));
        Line(h, SX(0.03), SY(0.5), SX(-0.01), SY(0.28)); LineTo(h, SX(0.07), SY(0.42));
        Line(h, SX(0.03), SY(0.66), SX(-0.01), SY(0.86)); LineTo(h, SX(0.07), SY(0.72));
    } else {
        Frame(h, SX(0.5), SY(0.43), SX(0.66), SY(0.57), pGrid);
        Line(h, SX(0.03), SY(0.4), SX(-0.01), SY(0.12)); LineTo(h, SX(0.07), SY(0.34));
        Line(h, SX(0.03), SY(0.6), SX(-0.01), SY(0.88)); LineTo(h, SX(0.07), SY(0.66));
    }
    SelectObject(h, pGrid);
    Line(h, SX(0.07), SY(cy), SX(0.9), SY(cy));
    SelectObject(h, d->fS);
    for (i = 0; i < DM_SEC; i++) {
        double xa = 0.07 + i * 0.083, xb = xa + 0.083, top = cy - IMIN(DmHalf(xa), DmHalf(xb)), bt = cy + IMIN(DmHalf(xa), DmHalf(xb)) * lo;
        int st = d->dmS[i];
        if (i > 0) { SelectObject(h, pGrid); Line(h, SX(xa), SY(cy - DmHalf(xa)), SX(xa), SY(cy + DmHalf(xa) * lo)); }
        if (st) {
            int sd = SaveDC(h), step = IMAX(5, d->lhS / 2) * (st == 2 ? 2 : 1);
            IntersectClipRect(h, SX(xa) + 2, SY(top) + 2, SX(xb) - 1, SY(bt) - 1);
            SelectObject(h, st == 1 ? (blink ? pAlert : pDim) : pDim);
            for (k = -shh; k < SX(xb) - SX(xa) + shh; k += step) Line(h, SX(xa) + k, SY(bt), SX(xa) + k + (SY(bt) - SY(top)), SY(top));
            RestoreDC(h, sd);
            integ -= st == 1 ? 9 : 4;
        }
        if (!view && SX(xb) - SX(xa) > d->cwS * 3)
            T(h, SX(xa) + 3, SY(cy) - d->lhS - 1, st == 1 ? TH.alert : st == 2 ? TH.mid : TH.dim, "%02d", i + 1);
    }
#undef SX
#undef SY
    return integ;
}

static void DrawDamage(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, colW = d->cwS * 24, wide = w - colW > hh * 1.6;
    int aw = wide ? w - colW : w, ah = hh - d->lhS - 4, sw, shh, L, Tp, i, integ, two, blink = fmod(d->t, 0.7) < 0.45;
    if (aw < 80 || ah < 30) return;
    sw = IMIN(aw - 8, (int)(ah * 3.2)); shh = (int)(sw / 3.2);
    two = ah >= shh * 13 / 10;
    if (two && shh * 2 + d->lhS * 2 > ah) { shh = (ah - d->lhS * 2) / 2; sw = (int)(shh * 3.2); }
    L = in.left + (aw - sw) / 2;
    Tp = in.top + (two ? (ah - shh * 2 - d->lhS * 2) / 2 : (ah - shh) / 2);
    integ = DmView(h, d, L, Tp, sw, shh, 0, blink);
    if (two) {
        SelectObject(h, d->fS);
        T(h, L, Tp, TH.dim, "PROFILE");
        T(h, L, Tp + shh + d->lhS * 2, TH.dim, "DECK PLAN");
        DmView(h, d, L, Tp + shh + d->lhS * 2, sw, (int)(shh * 0.8), 1, blink);
    }
    SelectObject(h, d->fS);
    T(h, in.left, in.bottom - d->lhS, TH.mid, "HULL INTEGRITY %3d%%  CREW 112", integ);
    if (wide) {
        int x = in.right - colW + d->cwS * 2, y = in.top, lh = d->lhS + 2;
        SelectObject(h, pGrid);
        Line(h, in.right - colW + d->cwS / 2, in.top, in.right - colW + d->cwS / 2, in.bottom);
        T(h, x, y, TH.hi, "SEC STATUS"); y += lh + 2;
        for (i = 0; i < DM_SEC && y + lh <= in.bottom; i++, y += lh) {
            if (d->dmS[i] == 1) T(h, x, y, blink ? TH.alert : TH.dim, "%02d  %s", i + 1, DM_FAULT[d->dmF[i]]);
            else if (d->dmS[i] == 2) T(h, x, y, TH.mid, "%02d  REPAIR %3d%%", i + 1, (int)(d->dmT[i] / 7 * 100));
            else T(h, x, y, TH.dim, "%02d  NOMINAL", i + 1);
        }
    }
}

/* ------------------------------------------------------------- seismograph */
/* Four seismometer channels; every so often an event arrives (P wave, then the larger
   S wave) at each station in turn, with pick markers and an event summary. */
static void UpdateSeismo(Dash *d, double sdt)
{
    d->smAcc += sdt * SM_HZ;
    while (d->smAcc >= 1) {
        double tt;
        int c;
        d->smAcc -= 1;
        d->smT += 1.0 / SM_HZ;
        tt = d->smT;
        if (tt >= d->smNext) {
            d->smEv++;
            d->smMag = 2.4 + Rf(&d->rng) * 3;
            d->smDepth = 5 + Ri(&d->rng, 40);
            d->smDist = 30 + Ri(&d->rng, 260);
            for (c = 0; c < SM_CH; c++) { d->smP[c] = tt + 0.6 + c * (0.5 + Rf(&d->rng) * 0.6); d->smS[c] = d->smP[c] + 1.6 + d->smDist / 90.0; }
            d->smNext = tt + 16 + Rf(&d->rng) * 12;
        }
        for (c = 0; c < SM_CH; c++) {
            double v = Gauss(&d->rng) * 0.025 + 0.05 * sin(tt * 1.3 + c * 2) + 0.02 * sin(tt * 7.1 + c), a = IMIN(1.0, (d->smMag - 2) / 3.5);
            double tp = tt - d->smP[c], ts = tt - d->smS[c];
            if (d->smEv && tp > 0 && tp < 30) v += a * 0.35 * exp(-tp / 2.5) * sin(tp * 2 * PI * 5.5) * IMIN(1.0, tp * 8);
            if (d->smEv && ts > 0 && ts < 40) v += a * 0.95 * exp(-ts / 4.0) * sin(ts * 2 * PI * 2.2 + sin(ts * 3)) * IMIN(1.0, ts * 3);
            if (v > 1) v = 1;
            if (v < -1) v = -1;
            d->sm[c][d->smI] = (float)v;
        }
        d->smI = (d->smI + 1) % SMN;
    }
}

static void DrawSeismo(HDC h, Dash *d, RECT in)
{
    static POINT pts[SMN];
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 4, rowH = hh / SM_CH, c, i, x0 = in.left + d->cwS * 6, tw = w - d->cwS * 6;
    double secs = SMN / (double)SM_HZ, pps = tw / secs;
    if (rowH < 12 || tw < 60) return;
    SelectObject(h, pGrid);
    for (i = 1; i < (int)secs; i++) { int x = in.right - (int)(i * pps); Line(h, x, in.top, x, in.top + rowH * SM_CH); }
    SelectObject(h, d->fS);
    for (c = 0; c < SM_CH; c++) {
        int y0 = in.top + c * rowH, base = y0 + rowH / 2, hot = 0, k;
        for (i = 0; i < SMN; i++) {
            float v = d->sm[c][(d->smI + i) % SMN];
            if (i > SMN - 40 && fabs(v) > 0.25) hot = 1;
            pts[i].x = x0 + (LONG)((double)i / (SMN - 1) * (tw - 1));
            pts[i].y = base - (LONG)(v * rowH * 0.46);
        }
        SelectObject(h, pGrid);
        Line(h, x0, y0 + rowH - 1, in.right, y0 + rowH - 1);
        SelectObject(h, hot ? pMid : pDim);
        Polyline(h, pts, SMN);
        T(h, in.left, y0 + 2, hot ? TH.hi : TH.mid, "ST%02d", 11 + c * 7);
        T(h, in.left, y0 + 2 + d->lhS, TH.dim, "BHZ");
        if (d->smEv) {
            double ap[2];
            ap[0] = d->smP[c]; ap[1] = d->smS[c];
            for (k = 0; k < 2; k++) {
                int x = in.right - (int)((d->smT - ap[k]) * pps);
                if (x < x0 || x > in.right || d->smT < ap[k]) continue;
                SelectObject(h, k ? pMid : pAlert);
                Line(h, x, y0 + 3, x, y0 + rowH - 4);
                T(h, x + 2, y0 + 2, k ? TH.mid : TH.alert, k ? "S" : "P");
            }
        }
    }
    if (d->smEv && d->smT > d->smS[0]) T(h, in.left, in.bottom - d->lhS, TH.hi, "EVENT %04d  M%.1f  DEPTH %d KM  DIST %d KM", 4100 + d->smEv, d->smMag, (int)d->smDepth, (int)d->smDist);
    else T(h, in.left, in.bottom - d->lhS, TH.mid, "%d CHANNELS  %d SPS  %s", SM_CH, SM_HZ, d->smEv && d->smT > d->smP[0] ? "TRIGGER" : "MONITORING");
}
