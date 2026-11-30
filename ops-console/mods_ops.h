/* Operations panels: globe, city map, radar, log, status matrix, progress, bars */

/* --------------------------------------------------------------- generators */
static int GenLog(Dash *d, char *o, int n)
{
    unsigned *r = &d->rng;
    const char *cd = CODES[Ri(r, NCODES)];
    switch (Ri(r, 16)) {
    case 0: _snprintf(o, n, "[%08X] HANDSHAKE %s-%02d ... OK", Rnd(r), cd, Ri(r, 99)); return 0;
    case 1: _snprintf(o, n, "TRACE %d.%d.%d.%d:%d -> RELAY %s", Ri(r, 223) + 1, Ri(r, 256), Ri(r, 256), Ri(r, 256), 1024 + Ri(r, 60000), cd); return 0;
    case 2: _snprintf(o, n, "DECRYPT BLK %04d  0x%08X  %3d%%", Ri(r, 9999), Rnd(r), Ri(r, 101)); return 0;
    case 3: _snprintf(o, n, "SYNC VEC [%+.4f %+.4f %+.4f]", Rf(r) * 2 - 1, Rf(r) * 2 - 1, Rf(r) * 2 - 1); return 3;
    case 4: _snprintf(o, n, "MEM 0x%08X: %02X %02X %02X %02X %02X %02X %02X %02X", Rnd(r) & 0x7FFFFFF0,
                      Ri(r, 256), Ri(r, 256), Ri(r, 256), Ri(r, 256), Ri(r, 256), Ri(r, 256), Ri(r, 256), Ri(r, 256)); return 3;
    case 5: _snprintf(o, n, ">> UPLINK SAT-%02d  AZ %06.2f  EL %05.2f", Ri(r, 48), Rf(r) * 360, Rf(r) * 90); return 1;
    case 6: _snprintf(o, n, "WARN: CHECKSUM MISMATCH SEG %03d", Ri(r, 999)); return 2;
    case 7: _snprintf(o, n, "AUTH TOKEN %08X%08X ACCEPTED", Rnd(r), Rnd(r)); return 1;
    case 8: _snprintf(o, n, "PKT LOSS %.2f%%  JITTER %.1fms  TTL %d", Rf(r) * 3, Rf(r) * 40, 32 + Ri(r, 96)); return 0;
    case 9: _snprintf(o, n, "INDEX %s/%04X ... %d RECORDS", cd, Ri(r, 65536), Ri(r, 900000)); return 0;
    case 10: _snprintf(o, n, "RECALIBRATING ARRAY %c%d ...", 'A' + Ri(r, 26), Ri(r, 64)); return 0;
    case 11: _snprintf(o, n, "GEO FIX %+08.4f %+09.4f  ERR %.1fM", Rf(r) * 160 - 80, Rf(r) * 360 - 180, Rf(r) * 9); return 1;
    case 12: _snprintf(o, n, "PROC %5d  %s.SYS  %3d%% CPU", Ri(r, 65535), cd, Ri(r, 100)); return 3;
    case 13: _snprintf(o, n, "ACCESS DENIED :: NODE %02d (RETRY %d)", Ri(r, 99), Ri(r, 9) + 1); return 2;
    case 14: _snprintf(o, n, "%s> compile --target=%s --opt=%d", cd, CODES[Ri(r, NCODES)], Ri(r, 4)); return 1;
    default: _snprintf(o, n, "HASH %08X%08X%04X", Rnd(r), Rnd(r), Ri(r, 65536)); return 3;
    }
}

static void GenTicker(Dash *d, char *o, int n)
{
    unsigned *r = &d->rng;
    int len = 0;
    o[0] = 0;
    while (len < 260 && len < n - 80) {
        char it[96];
        switch (Ri(r, 9)) {
        case 0: _snprintf(it, sizeof it, "SAT-%02d NOMINAL", Ri(r, 48)); break;
        case 1: _snprintf(it, sizeof it, "%s GRID SYNC %d%%", CODES[Ri(r, NCODES)], 60 + Ri(r, 41)); break;
        case 2: _snprintf(it, sizeof it, "THREAT MATRIX %d.%02d", Ri(r, 9), Ri(r, 100)); break;
        case 3: _snprintf(it, sizeof it, "NODE %s ONLINE", CODES[Ri(r, NCODES)]); break;
        case 4: _snprintf(it, sizeof it, "BANDWIDTH %d.%d TB/S", Ri(r, 90) + 10, Ri(r, 10)); break;
        case 5: _snprintf(it, sizeof it, "LATENCY %d MS", Ri(r, 400) + 4); break;
        case 6: _snprintf(it, sizeof it, "KEY ROTATION %08X COMPLETE", Rnd(r)); break;
        case 7: _snprintf(it, sizeof it, "ANOMALY FLAGGED SECTOR %c%d", 'A' + Ri(r, 26), Ri(r, 99)); break;
        default: _snprintf(it, sizeof it, "PACKETS %d,%03d,%03d", Ri(r, 999), Ri(r, 1000), Ri(r, 1000)); break;
        }
        it[sizeof it - 1] = 0;
        strcat(o, it);
        strcat(o, "   ///   ");
        len = (int)strlen(o);
    }
}

static void LogAdd(Dash *d)
{
    int i = d->logHead;
    d->logC[i] = (unsigned char)GenLog(d, d->logL[i], sizeof d->logL[i] - 1);
    d->logL[i][sizeof d->logL[i] - 1] = 0;
    d->logHead = (d->logHead + 1) % LOGN;
    if (d->logCount < LOGN) d->logCount++;
    d->logScroll = 1.0;
    d->typeChars = 0;
}

static void RandomLand(Dash *d, double *lat, double *lon)
{
    for (;;) {
        const CoastPoly *cp = &COAST[Ri(&d->rng, NCOAST)];
        int k;
        if (!cp->land && Ri(&d->rng, 3)) continue;
        if (cp->p == C_ANT) continue;
        k = Ri(&d->rng, cp->n);
        *lat = cp->p[k][1] + (Rf(&d->rng) - 0.5) * 3.0;
        *lon = cp->p[k][0] + (Rf(&d->rng) - 0.5) * 3.0;
        return;
    }
}

static void PickTarget(Dash *d)
{
    int i;
    double a = Rf(&d->rng) * 2 * PI, lat, lon;
    RandomLand(d, &d->tLat, &d->tLon);
    _snprintf(d->tName, sizeof d->tName, "%s-%02d", CODES[Ri(&d->rng, NCODES)], Ri(&d->rng, 100));
    _snprintf(d->tGrid, sizeof d->tGrid, "%c%c-%03d/%02d", 'A' + Ri(&d->rng, 26), 'A' + Ri(&d->rng, 26), Ri(&d->rng, 1000), Ri(&d->rng, 100));
    for (i = 0; i < 3; i++) {
        d->cPh[i][0] = Rf(&d->rng) * 6.28; d->cPh[i][1] = Rf(&d->rng) * 6.28; d->cPh[i][2] = Rf(&d->rng) * 6.28;
        d->cOff[i][0] = (Rf(&d->rng) - 0.5) * 4.0; d->cOff[i][1] = (Rf(&d->rng) - 0.5) * 5.0;
    }
    lat = d->tLat + sin(a) * 4.5;
    lon = d->tLon + cos(a) * 4.5;
    for (i = 0; i < TRK; i++) {
        double f = (double)i / (TRK - 1);
        d->trk[i][0] = lat + (d->tLat - lat) * f + (i && i < TRK - 1 ? (Rf(&d->rng) - 0.5) * 1.2 : 0);
        d->trk[i][1] = lon + (d->tLon - lon) * f + (i && i < TRK - 1 ? (Rf(&d->rng) - 0.5) * 1.2 : 0);
    }
}

static void NewProg(Dash *d, int i)
{
    d->pLbl[i] = Ri(&d->rng, NTASKS);
    d->pVal[i] = 0;
    d->pRate[i] = 0.04 + Rf(&d->rng) * 0.18;
    d->pHold[i] = 0;
    d->pStall[i] = 0;
}

/* -------------------------------------------------------------------- city */
#define CB 100.0
static double RiverY(double x) { return 160 * sin(x / 610.0) + 70 * sin(x / 233.0 + 1.3); }

static void CityRoute(Dash *d)
{
    double x = d->rtn ? d->rt[d->rtn - 1][0] : 0, y = d->rtn ? d->rt[d->rtn - 1][1] : 4 * CB;
    int k, dir = Ri(&d->rng, 4);
    x = floor(x / CB + 0.5) * CB;
    y = floor(y / CB + 0.5) * CB;
    d->rtn = 0;
    d->rt[d->rtn][0] = x; d->rt[d->rtn][1] = y; d->rtn++;
    for (k = 0; k < 9 && d->rtn < RTN; k++) {
        int len = 1 + Ri(&d->rng, 3);
        if (k % 2 == 0) x += len * CB * ((dir & 1) ? -1 : 1) * (Ri(&d->rng, 5) == 0 ? -1 : 1);
        else y += len * CB * ((dir & 2) ? -1 : 1) * (Ri(&d->rng, 5) == 0 ? -1 : 1);
        d->rt[d->rtn][0] = x; d->rt[d->rtn][1] = y; d->rtn++;
    }
    d->rtLen = 0;
    for (k = 1; k < d->rtn; k++) d->rtLen += fabs(d->rt[k][0] - d->rt[k - 1][0]) + fabs(d->rt[k][1] - d->rt[k - 1][1]);
    d->rtP = 0;
    d->unitId = Ri(&d->rng, 40) + 1;
}

static void CityAt(Dash *d, double p, double *x, double *y, double *hdg)
{
    int k;
    for (k = 1; k < d->rtn; k++) {
        double sl = fabs(d->rt[k][0] - d->rt[k - 1][0]) + fabs(d->rt[k][1] - d->rt[k - 1][1]);
        if (p <= sl || k == d->rtn - 1) {
            double f = sl > 0 ? IMIN(1.0, p / sl) : 1;
            *x = d->rt[k - 1][0] + (d->rt[k][0] - d->rt[k - 1][0]) * f;
            *y = d->rt[k - 1][1] + (d->rt[k][1] - d->rt[k - 1][1]) * f;
            *hdg = atan2(d->rt[k][0] - d->rt[k - 1][0], -(d->rt[k][1] - d->rt[k - 1][1])) / D2R;
            if (*hdg < 0) *hdg += 360;
            return;
        }
        p -= sl;
    }
    *x = d->rt[0][0]; *y = d->rt[0][1]; *hdg = 0;
}

static void UpdateCity(Dash *d, double sdt)
{
    d->rtP += sdt * 55;
    if (d->rtP >= d->rtLen) CityRoute(d);
    CityAt(d, d->rtP, &d->ux, &d->uy, &d->uHdg);
    d->cvx += (d->ux - d->cvx) * IMIN(1.0, sdt * 0.35);
    d->cvy += (d->uy - d->cvy) * IMIN(1.0, sdt * 0.35);
}

static void DrawCity(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, sd, k;
    double s = IMAX(w, hh * 1.4) / (CB * 10.0);
    double cx = (in.left + in.right) / 2.0, cy = (in.top + in.bottom) / 2.0;
    double wx0 = d->cvx - (w / 2.0) / s, wx1 = d->cvx + (w / 2.0) / s, wy0 = d->cvy - (hh / 2.0) / s, wy1 = d->cvy + (hh / 2.0) / s;
    int bx, by, bx0 = (int)floor(wx0 / CB) - 1, bx1 = (int)floor(wx1 / CB) + 1, by0 = (int)floor(wy0 / CB) - 1, by1 = (int)floor(wy1 / CB) + 1;
    int blink = fmod(d->t, 0.8) < 0.5;
    POINT pts[300];
#define CXP(wx) ((int)(cx + ((wx) - d->cvx) * s))
#define CYP(wy) ((int)(cy + ((wy) - d->cvy) * s))
    if (w < 40 || hh < 40) return;
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, in.right, in.bottom);
    /* streets */
    for (bx = bx0; bx <= bx1; bx++) { SelectObject(h, bx % 4 == 0 ? pDim : pGrid); Line(h, CXP(bx * CB), in.top, CXP(bx * CB), in.bottom); }
    for (by = by0; by <= by1; by++) { SelectObject(h, by % 4 == 0 ? pDim : pGrid); Line(h, in.left, CYP(by * CB), in.right, CYP(by * CB)); }
    /* river */
    {
        int n = 0;
        double x, step = (wx1 - wx0 + 200) / 140.0;
        for (x = wx0 - 100; x <= wx1 + 100 && n < 145; x += step) { pts[n].x = CXP(x); pts[n].y = CYP(RiverY(x) - 48); n++; }
        for (k = n - 1; k >= 0 && n < 295; k--) { pts[n].x = pts[k].x; pts[n].y = CYP(RiverY(wx0 - 100 + k * step) + 48); n++; }
        SelectObject(h, GetStockObject(NULL_PEN));
        SelectObject(h, bDisk);
        Polygon(h, pts, n);
        SelectObject(h, pMid);
        Polyline(h, pts, n / 2);
        Polyline(h, pts + n / 2, n - n / 2);
    }
    /* blocks */
    for (bx = bx0; bx <= bx1; bx++)
        for (by = by0; by <= by1; by++) {
            unsigned hs = Hash3(bx, by, d->cSeed);
            double l = bx * CB + 10, t = by * CB + 10, r = (bx + 1) * CB - 10, b = (by + 1) * CB - 10;
            double ry = RiverY((bx + 0.5) * CB);
            if (fabs((by + 0.5) * CB - ry) < 100) continue;
            if (hs % 11 == 0) {
                Frame(h, CXP(l), CYP(t), CXP(r), CYP(b), pDim);
                for (k = 0; k < 5; k++) {
                    unsigned q = Hash3(bx * 7 + k, by, d->cSeed + 9);
                    Circle(h, CXP(l + 10 + q % 60), CYP(t + 10 + (q >> 8) % 60), IMAX(2, (int)(4 * s)), pDim, NULL);
                }
                continue;
            }
            {
                int n = 1 + (hs >> 3) % 4;
                double sx = l + (r - l) * (0.35 + ((hs >> 6) % 30) / 100.0), sy = t + (b - t) * (0.35 + ((hs >> 11) % 30) / 100.0);
                double R[4][4];
                int i;
                if (n == 1) { R[0][0] = l; R[0][1] = t; R[0][2] = r; R[0][3] = b; }
                else if (n == 2) {
                    if (hs & 1) { R[0][0] = l; R[0][1] = t; R[0][2] = sx - 3; R[0][3] = b; R[1][0] = sx + 3; R[1][1] = t; R[1][2] = r; R[1][3] = b; }
                    else { R[0][0] = l; R[0][1] = t; R[0][2] = r; R[0][3] = sy - 3; R[1][0] = l; R[1][1] = sy + 3; R[1][2] = r; R[1][3] = b; }
                } else {
                    n = 4;
                    R[0][0] = l; R[0][1] = t; R[0][2] = sx - 3; R[0][3] = sy - 3;
                    R[1][0] = sx + 3; R[1][1] = t; R[1][2] = r; R[1][3] = sy - 3;
                    R[2][0] = l; R[2][1] = sy + 3; R[2][2] = sx - 3; R[2][3] = b;
                    R[3][0] = sx + 3; R[3][1] = sy + 3; R[3][2] = r; R[3][3] = b;
                }
                for (i = 0; i < n; i++) {
                    int hl = (hs >> (i * 3)) % 23 == 0;
                    Box(h, CXP(R[i][0]), CYP(R[i][1]), CXP(R[i][2]), CYP(R[i][3]), bBldg);
                    Frame(h, CXP(R[i][0]), CYP(R[i][1]), CXP(R[i][2]), CYP(R[i][3]), hl ? pMid : pDim);
                }
            }
            if (hs % 29 == 0) {
                int px = CXP((bx + 0.5) * CB), py = CYP((by + 0.5) * CB), q = IMAX(3, (int)(5 * s));
                SelectObject(h, pHi);
                Line(h, px - q, py, px, py - q); LineTo(h, px + q, py); LineTo(h, px, py + q); LineTo(h, px - q, py);
                SelectObject(h, d->fS);
                T(h, px + q + 3, py - d->lhS / 2, TH.mid, "CAM-%03d", hs % 1000);
            }
        }
    /* route */
    {
        double tx = d->rt[d->rtn - 1][0], ty = d->rt[d->rtn - 1][1], acc = 0;
        int ix = CXP(d->ux), iy = CYP(d->uy), q = IMAX(4, d->lhS / 2);
        SelectObject(h, pMid);
        for (k = 0; k < d->rtn; k++) pts[k].x = CXP(d->rt[k][0]), pts[k].y = CYP(d->rt[k][1]);
        Polyline(h, pts, d->rtn);
        SelectObject(h, pAlert2);
        MoveToEx(h, pts[0].x, pts[0].y, NULL);
        for (k = 1; k < d->rtn; k++) {
            double sl = fabs(d->rt[k][0] - d->rt[k - 1][0]) + fabs(d->rt[k][1] - d->rt[k - 1][1]);
            if (acc + sl >= d->rtP) { LineTo(h, ix, iy); break; }
            LineTo(h, pts[k].x, pts[k].y);
            acc += sl;
        }
        for (k = 0; k < 3; k++) {
            double ph = fmod(d->t * 0.9 + k / 3.0, 1.0);
            SelectObject(h, pRamp[(int)((1 - ph) * 14)]);
            SelectObject(h, GetStockObject(NULL_BRUSH));
            Ellipse(h, CXP(tx) - (int)(q + ph * q * 4), CYP(ty) - (int)(q + ph * q * 4), CXP(tx) + (int)(q + ph * q * 4), CYP(ty) + (int)(q + ph * q * 4));
        }
        SelectObject(h, d->fS);
        T(h, CXP(tx) + q * 2, CYP(ty) - d->lhS, TH.hi, "DEST %c%d", 'A' + (d->unitId % 26), d->unitId);
        Circle(h, ix, iy, q * 2, blink ? pAlert : pMid, NULL);
        Box(h, ix - q / 2 - 1, iy - q / 2 - 1, ix + q / 2 + 1, iy + q / 2 + 1, bAlert);
        T(h, ix + q * 2 + 4, iy + 2, TH.alert, "UNIT %02d", d->unitId);
    }
    RestoreDC(h, sd);
    SelectObject(h, d->fS);
    T(h, in.left + 6, in.top + 4, TH.hi, "UNIT %02d  SPD %d KM/H  HDG %03.0f", d->unitId, 38 + (int)(fabs(sin(d->t * 0.3)) * 30), d->uHdg);
    T(h, in.left + 6, in.bottom - d->lhS - 4, TH.mid, "GRID E%+06.0f N%+06.0f", d->cvx, -d->cvy);
    {
        int sl = (int)(2 * CB * s), x1 = in.right - 8, y = in.bottom - 8;
        SelectObject(h, pHi);
        Line(h, x1 - sl, y, x1, y); Line(h, x1 - sl, y - 5, x1 - sl, y); Line(h, x1, y - 5, x1, y);
        TR(h, x1, y - d->lhS - 6, TH.mid, "200 M");
    }
#undef CXP
#undef CYP
}

/* -------------------------------------------------------------------- globe */
typedef struct { double cx, cy, R, crl, srl, ct, st; } Proj;

static int ProjV(const Proj *p, double X, double Y, double Z, POINT *o)
{
    double x1 = X * p->crl - Z * p->srl, z1 = X * p->srl + Z * p->crl;
    double y2 = Y * p->ct - z1 * p->st, z2 = Y * p->st + z1 * p->ct;
    double sx = p->cx + x1 * p->R, sy = p->cy - y2 * p->R;
    if (sx < -30000) sx = -30000;
    if (sx > 30000) sx = 30000;
    if (sy < -30000) sy = -30000;
    if (sy > 30000) sy = 30000;
    o->x = (LONG)sx;
    o->y = (LONG)sy;
    return z2 > 0.0;
}

static void LL2V(double lat, double lon, double *v)
{
    double cl = cos(lat * D2R);
    v[0] = cl * sin(lon * D2R);
    v[1] = sin(lat * D2R);
    v[2] = cl * cos(lon * D2R);
}

static int ProjLL(const Proj *p, double lat, double lon, POINT *o)
{
    double v[3];
    LL2V(lat, lon, v);
    return ProjV(p, v[0], v[1], v[2], o);
}

typedef struct { HDC h; POINT pts[512]; int n; } Run;

static void RunFlush(Run *r)
{
    if (r->n > 1) Polyline(r->h, r->pts, r->n);
    r->n = 0;
}

static void RunAdd(Run *r, POINT p, int vis)
{
    if (!vis) { RunFlush(r); return; }
    r->pts[r->n++] = p;
    if (r->n == 512) { Polyline(r->h, r->pts, r->n); r->pts[0] = p; r->n = 1; }
}

static void DrawLatLine(Run *r, const Proj *p, double lat, double lon0, double lon1, double step)
{
    double lon;
    POINT pt;
    for (lon = lon0; lon <= lon1 + 1e-9; lon += step) RunAdd(r, pt, ProjLL(p, lat, lon, &pt));
    RunFlush(r);
}

static void DrawLonLine(Run *r, const Proj *p, double lon, double lat0, double lat1, double step)
{
    double lat;
    POINT pt;
    for (lat = lat0; lat <= lat1 + 1e-9; lat += step) RunAdd(r, pt, ProjLL(p, lat, lon, &pt));
    RunFlush(r);
}

static void DrawCoast(Run *r, const Proj *p, double maxStep)
{
    int c, i, k, steps;
    POINT pt;
    for (c = 0; c < NCOAST; c++) {
        const CoastPoly *cp = &COAST[c];
        int segs = cp->closed ? cp->n : cp->n - 1;
        for (i = 0; i < segs; i++) {
            double lo0 = cp->p[i][0], la0 = cp->p[i][1];
            double lo1 = cp->p[(i + 1) % cp->n][0], la1 = cp->p[(i + 1) % cp->n][1];
            double dd = fabs(lo1 - lo0) > fabs(la1 - la0) ? fabs(lo1 - lo0) : fabs(la1 - la0);
            steps = (int)(dd / maxStep) + 1;
            for (k = (i == 0 ? 0 : 1); k <= steps; k++) {
                double f = (double)k / steps;
                double la = la0 + (la1 - la0) * f, lo = lo0 + (lo1 - lo0) * f;
                double nla = 0.30 * sin(la * 7.3 + lo * 3.1) + 0.16 * sin(la * 17.9 - lo * 13.3) + 0.08 * sin(la * 43.1 + lo * 37.7);
                double nlo = 0.30 * sin(lo * 6.7 - la * 2.9) + 0.16 * sin(lo * 19.1 + la * 11.7) + 0.08 * sin(lo * 41.3 - la * 39.1);
                RunAdd(r, pt, ProjLL(p, la + nla, lo + nlo, &pt));
            }
        }
        RunFlush(r);
    }
}

static void Brackets(HDC h, int cx, int cy, int s, int len)
{
    Line(h, cx - s, cy - s + len, cx - s, cy - s); LineTo(h, cx - s + len, cy - s);
    Line(h, cx + s - len, cy - s, cx + s, cy - s); LineTo(h, cx + s, cy - s + len);
    Line(h, cx + s, cy + s - len, cx + s, cy + s); LineTo(h, cx + s - len, cy + s);
    Line(h, cx - s + len, cy + s, cx - s, cy + s); LineTo(h, cx - s, cy + s - len);
}

static void UpdateGlobe(Dash *d, double sdt)
{
    int i;
    d->gt += sdt;
    switch (d->gs) {
    case 0:
        d->rotLon = WrapDeg(d->rotLon + sdt * 11);
        d->tilt += (18 - d->tilt) * IMIN(1.0, sdt * 1.5);
        d->zoom += (1 - d->zoom) * IMIN(1.0, sdt * 2);
        if (d->gt >= d->gdur) {
            PickTarget(d);
            d->fLon = d->rotLon; d->fTilt = d->tilt; d->fZoom = d->zoom;
            d->gs = 1; d->gt = 0; d->gdur = 4.0;
        }
        break;
    case 1: {
        double f = d->gt / d->gdur, e = Smooth(f / 0.55), ez = Smooth((f - 0.3) / 0.7);
        d->rotLon = WrapDeg(d->fLon + WrapDeg(d->tLon - d->fLon) * e);
        d->tilt = d->fTilt + (d->tLat - d->fTilt) * e;
        d->zoom = d->fZoom * pow(ZMAX / d->fZoom, ez);
        if (d->gt >= d->gdur) { d->gs = 2; d->gt = 0; d->gdur = 6.0; }
        break; }
    case 2:
        d->rotLon = d->tLon; d->tilt = d->tLat;
        d->zoom = ZMAX * (1 + 0.12 * d->gt / d->gdur);
        if (d->gt >= d->gdur) { d->gs = 3; d->gt = 0; d->gdur = 3.0; d->fZoom = d->zoom; d->fTilt = d->tilt; }
        break;
    case 3: {
        double e = Smooth(d->gt / d->gdur);
        d->zoom = d->fZoom * pow(1.0 / d->fZoom, e);
        d->tilt = d->fTilt + (18 - d->fTilt) * e;
        d->rotLon = WrapDeg(d->rotLon + sdt * 11 * e);
        if (d->gt >= d->gdur) { d->gs = 0; d->gt = 0; d->gdur = 6 + Rf(&d->rng) * 7; d->zoom = 1; }
        break; }
    }
    for (i = 0; i < ARCS; i++) {
        d->aP[i] += sdt * d->aSpd[i];
        if (d->aP[i] > 1) {
            d->aP[i] = 0;
            if (Ri(&d->rng, 3) == 0) { d->aA[i] = Ri(&d->rng, NODES); do d->aB[i] = Ri(&d->rng, NODES); while (d->aB[i] == d->aA[i]); }
        }
    }
}

static void DrawGlobe(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, i, k, sd;
    int mn = IMIN(w, hh);
    double cx = (in.left + in.right) / 2.0, cy = (in.top + in.bottom) / 2.0;
    double base = mn * 0.40;
    Proj p;
    Run r;
    POINT pt;
    int blink = fmod(d->t, 0.8) < 0.5;

    if (w < 20 || hh < 20) return;
    p.cx = cx; p.cy = cy; p.R = base * d->zoom;
    p.crl = cos(d->rotLon * D2R); p.srl = sin(d->rotLon * D2R);
    p.ct = cos(d->tilt * D2R); p.st = sin(d->tilt * D2R);
    r.h = h; r.n = 0;

    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, in.right, in.bottom);
    SelectObject(h, GetStockObject(NULL_PEN));
    SelectObject(h, bDisk);
    if (p.R < 12000) Ellipse(h, (int)(cx - p.R), (int)(cy - p.R), (int)(cx + p.R), (int)(cy + p.R));
    else Box(h, in.left, in.top, in.right, in.bottom, bDisk);

    if (d->zoom > 1.6) {
        int lat, lon;
        SelectObject(h, pGrid);
        for (lat = -85; lat <= 85; lat += 5) if (lat % 15) DrawLatLine(&r, &p, lat, -180, 180, 3);
        for (lon = -180; lon < 180; lon += 5) if (lon % 15) DrawLonLine(&r, &p, lon, -85, 85, 3);
    }
    if (d->zoom > 3.0 && d->gs != 0) {
        double la, lo, l0 = floor(d->tLat) - 9, o0 = floor(d->tLon) - 14;
        SelectObject(h, pGrid);
        for (la = l0; la <= l0 + 18; la += 1) if (fmod(fabs(la), 5.0) != 0) DrawLatLine(&r, &p, la, o0, o0 + 28, 0.5);
        for (lo = o0; lo <= o0 + 28; lo += 1) if (fmod(fabs(lo), 5.0) != 0) DrawLonLine(&r, &p, lo, l0, l0 + 18, 0.5);
    }
    {
        int lat, lon;
        SelectObject(h, pDim);
        for (lat = -75; lat <= 75; lat += 15) if (lat) DrawLatLine(&r, &p, lat, -180, 180, 4);
        for (lon = -180; lon < 180; lon += 15) DrawLonLine(&r, &p, lon, -90, 90, 4);
        SelectObject(h, pMid);
        DrawLatLine(&r, &p, 0, -180, 180, 3);
    }
    {
        double st = d->zoom > 3 ? 0.12 : (d->zoom > 1.5 ? 0.8 : 2.0);
        SelectObject(h, pGlow);
        DrawCoast(&r, &p, st);
        SelectObject(h, pHi);
        DrawCoast(&r, &p, st);
    }
    if (d->zoom > 2.2 && d->gs != 0) {
        int c, a;
        SelectObject(h, pMid);
        for (c = 0; c < 3; c++) {
            double clat = d->tLat + d->cOff[c][0], clon = d->tLon + d->cOff[c][1];
            double kc = cos(clat * D2R);
            if (kc < 0.25) kc = 0.25;
            for (k = 1; k <= 4; k++) {
                double rad = 0.38 * k * (1.0 + 0.3 * c);
                for (a = 0; a <= 72; a++) {
                    double ang = a * (2 * PI / 72);
                    double rr = rad * (1 + 0.22 * sin(3 * ang + d->cPh[c][0] + k * 0.4) + 0.12 * sin(5 * ang + d->cPh[c][1]) +
                                       0.07 * sin(7 * ang + d->cPh[c][2]));
                    RunAdd(&r, pt, ProjLL(&p, clat + rr * sin(ang), clon + rr * cos(ang) / kc, &pt));
                }
                RunFlush(&r);
            }
        }
        if (d->gs == 2 || (d->gs == 1 && d->gt / d->gdur > 0.8)) {
            SelectObject(h, pAlert);
            for (i = 0; i < TRK; i++) RunAdd(&r, pt, ProjLL(&p, d->trk[i][0], d->trk[i][1], &pt));
            RunFlush(&r);
            for (i = 0; i < TRK - 1; i++)
                if (ProjLL(&p, d->trk[i][0], d->trk[i][1], &pt)) Box(h, pt.x - 2, pt.y - 2, pt.x + 3, pt.y + 3, bAlert);
        }
    }
    SelectObject(h, pDim);
    for (i = 0; i < ARCS; i++) {
        double a[3], b[3], om, so, v[3];
        int s;
        LL2V(d->nLat[d->aA[i]], d->nLon[d->aA[i]], a);
        LL2V(d->nLat[d->aB[i]], d->nLon[d->aB[i]], b);
        om = acos(IMAX(-1.0, IMIN(1.0, a[0] * b[0] + a[1] * b[1] + a[2] * b[2])));
        so = sin(om);
        if (so < 1e-4) continue;
        for (s = 0; s <= 28; s++) {
            double f = s / 28.0, s1 = sin((1 - f) * om) / so, s2 = sin(f * om) / so;
            double lift = 1 + 0.18 * sin(PI * f) * IMIN(1.0, om);
            for (k = 0; k < 3; k++) v[k] = (a[k] * s1 + b[k] * s2) * lift;
            RunAdd(&r, pt, ProjV(&p, v[0], v[1], v[2], &pt));
        }
        RunFlush(&r);
        {
            double f = d->aP[i], s1 = sin((1 - f) * om) / so, s2 = sin(f * om) / so;
            double lift = 1 + 0.18 * sin(PI * f) * IMIN(1.0, om);
            for (k = 0; k < 3; k++) v[k] = (a[k] * s1 + b[k] * s2) * lift;
            if (ProjV(&p, v[0], v[1], v[2], &pt)) Box(h, pt.x - 2, pt.y - 2, pt.x + 2, pt.y + 2, bHi);
        }
    }
    for (i = 0; i < NODES; i++) {
        if (ProjLL(&p, d->nLat[i], d->nLon[i], &pt)) {
            Box(h, pt.x - 2, pt.y - 2, pt.x + 3, pt.y + 3, (i % 7 == 0 && blink) ? bAlert : bHi);
            if (!d->mini && i < 8) {
                SelectObject(h, d->fS);
                T(h, pt.x + 5, pt.y - d->lhS, TH.mid, "N%02d", i);
            }
        }
    }
    SelectObject(h, GetStockObject(NULL_BRUSH));
    SelectObject(h, pMid);
    if (p.R < 12000) Ellipse(h, (int)(cx - p.R), (int)(cy - p.R), (int)(cx + p.R), (int)(cy + p.R));
    if (d->gs == 2) {
        int y = in.top + (int)(fmod(d->gt * 0.45, 1.0) * hh);
        SelectObject(h, pRamp[9]);
        Line(h, in.left, y, in.right, y);
        SelectObject(h, pRamp[4]);
        Line(h, in.left, y - 3, in.right, y - 3);
    }
    RestoreDC(h, sd);

    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, in.right, in.bottom);
    {
        double rb = mn * 0.47, rot = d->t * 4;
        Circle(h, (int)cx, (int)cy, (int)rb, pDim, NULL);
        for (k = 0; k < 72; k++) {
            double a = (k * 5 + rot) * D2R, l = (k % 6 == 0) ? mn * 0.025 : mn * 0.01;
            SelectObject(h, k % 6 == 0 ? pMid : pDim);
            Line(h, (int)(cx + sin(a) * rb), (int)(cy - cos(a) * rb), (int)(cx + sin(a) * (rb - l)), (int)(cy - cos(a) * (rb - l)));
        }
    }
    RestoreDC(h, sd);

    if (d->gs == 1 || d->gs == 2) {
        double e = d->gs == 1 ? Smooth(d->gt / d->gdur) : 1.0;
        int s = (int)(mn * 0.38 * (1 - e) + mn * 0.055 * e);
        int icx = (int)cx, icy = (int)cy, lock = d->gs == 2;
        SelectObject(h, lock && blink ? pAlert2 : pHi2);
        Brackets(h, icx, icy, s, IMAX(4, s / 3));
        SelectObject(h, pDim);
        Line(h, (int)(cx - mn * 0.47), icy, icx - s - 4, icy);
        Line(h, icx + s + 4, icy, (int)(cx + mn * 0.47), icy);
        Line(h, icx, (int)(cy - mn * 0.47), icx, icy - s - 4);
        Line(h, icx, icy + s + 4, icx, (int)(cy + mn * 0.47));
        SelectObject(h, pAlert);
        Line(h, icx - 4, icy, icx + 5, icy);
        Line(h, icx, icy - 4, icx, icy + 5);
        if (lock) {
            for (k = 0; k < 3; k++) {
                double ph = fmod(d->gt * 0.7 + k / 3.0, 1.0);
                Circle(h, icx, icy, (int)(s + ph * mn * 0.3), pRamp[(int)((1 - ph) * 12)], NULL);
            }
            if (!d->mini) {
                unsigned *rg = &d->rng;
                int lh = d->lhS + 1, bw = d->cwS * 26, bx = icx + s + 18, by = icy - s - lh * 7 - 10;
                if (bx + bw > in.right - 4) bx = icx - s - 18 - bw;
                if (by < in.top + 4) by = in.top + 4;
                SelectObject(h, pDim);
                Line(h, icx + s, icy - s, bx + (bx > icx ? 0 : bw), by + lh * 7 + 6);
                Box(h, bx, by, bx + bw, by + lh * 7 + 8, bPanel);
                Frame(h, bx, by, bx + bw, by + lh * 7 + 8, pMid);
                SelectObject(h, d->fS);
                T(h, bx + 6, by + 4, TH.alert, "TGT   %s", d->tName);
                T(h, bx + 6, by + 4 + lh, TH.hi, "GRID  %s", d->tGrid);
                T(h, bx + 6, by + 4 + lh * 2, TH.hi, "LAT   %+09.5f", d->tLat + (Rf(rg) - 0.5) * 0.0004);
                T(h, bx + 6, by + 4 + lh * 3, TH.hi, "LON   %+010.5f", d->tLon + (Rf(rg) - 0.5) * 0.0004);
                T(h, bx + 6, by + 4 + lh * 4, TH.mid, "ELEV  %4d M", 120 + (int)(fabs(sin(d->tLat * 7)) * 2400));
                T(h, bx + 6, by + 4 + lh * 5, TH.mid, "SIG   -%04.1f dB", 40 + Rf(rg) * 3);
                T(h, bx + 6, by + 4 + lh * 6, TH.mid, "CONF  %3d%%", IMIN(99, 60 + (int)(d->gt * 7)));
            }
        }
    }
    SelectObject(h, d->fS);
    {
        const char *st = d->gs == 0 ? "MODE: WIDE-AREA SCAN" : d->gs == 1 ? "ACQUIRING TARGET..." :
                         d->gs == 2 ? "TARGET LOCKED" : "RELEASING LOCK";
        T(h, in.left + 6, in.top + 4, d->gs == 2 && blink ? TH.alert : TH.hi, "%s", st);
        if (!d->mini) {
            char b[64];
            T(h, in.left + 6, in.top + 4 + d->lhS, TH.dim, "PROJ ORTHO  SRC %s", CODES[d->hdrCode]);
            T(h, in.left + 6, in.bottom - d->lhS - 4, TH.mid, "ROT %+07.2f  TILT %+06.2f  ZOOM x%05.2f", d->rotLon, d->tilt, d->zoom);
            _snprintf(b, sizeof b, "NODES %02d  LINKS %02d", NODES, ARCS);
            b[63] = 0;
            TR(h, in.right - 6, in.bottom - d->lhS - 4, TH.mid, b);
        }
    }
}

/* -------------------------------------------------------------------- radar */
static void UpdateRadar(Dash *d, double sdt)
{
    int i;
    double prev = d->sweep, ds = sdt * 80;
    d->sweep = fmod(d->sweep + ds, 360.0);
    for (i = 0; i < BLIPS; i++) {
        double df = fmod(d->bAng[i] - prev + 720.0, 360.0);
        if (df <= ds) d->bI[i] = 1.0;
        d->bI[i] -= sdt * 0.3;
        if (d->bI[i] < 0) {
            d->bI[i] = 0;
            if (Rf(&d->rng) < sdt * 0.25) { d->bAng[i] = Rf(&d->rng) * 360; d->bR[i] = 0.15 + Rf(&d->rng) * 0.8; d->bId[i] = Ri(&d->rng, 100); }
        }
        d->bAng[i] = fmod(d->bAng[i] + sdt * 1.5 + 360.0, 360.0);
    }
}

static void DrawRadar(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 2, i, k;
    int rad = IMIN(w, hh) / 2 - 4, cx = in.left + w / 2, cy = in.top + hh / 2 + 2;
    char b[40];
    if (rad < 10) return;
    for (k = 1; k <= 4; k++) Circle(h, cx, cy, rad * k / 4, pGrid, NULL);
    SelectObject(h, pGrid);
    Line(h, cx - rad, cy, cx + rad, cy);
    Line(h, cx, cy - rad, cx, cy + rad);
    Circle(h, cx, cy, rad, pDim, NULL);
    for (k = 0; k < 16; k++) {
        double a = (d->sweep - (15 - k) * 2.6) * D2R;
        SelectObject(h, pRamp[k]);
        Line(h, cx, cy, cx + (int)(sin(a) * rad), cy - (int)(cos(a) * rad));
    }
    SelectObject(h, d->fS);
    for (i = 0; i < BLIPS; i++) {
        if (d->bI[i] > 0.04) {
            double a = d->bAng[i] * D2R;
            int x = cx + (int)(sin(a) * rad * d->bR[i]), y = cy - (int)(cos(a) * rad * d->bR[i]);
            Box(h, x - 2, y - 2, x + 3, y + 3, d->bId[i] % 6 == 0 ? bAlert : bRamp[(int)(d->bI[i] * 15)]);
            T(h, x + 5, y - d->lhS / 2, Mix(TH.bg, TH.hi, d->bI[i]), "T%02d", d->bId[i]);
        }
    }
    _snprintf(b, sizeof b, "BRG %03d", (int)d->sweep); b[39] = 0;
    T(h, in.left, in.bottom - d->lhS, TH.mid, "RNG 400KM");
    TR(h, in.right, in.bottom - d->lhS, TH.mid, b);
}

/* ---------------------------------------------------------------------- log */
static void UpdateLog(Dash *d, double sdt)
{
    d->logAcc += sdt * 4.5 * (0.6 + Rf(&d->rng));
    while (d->logAcc >= 1) { LogAdd(d); d->logAcc -= 1; }
    d->logScroll -= sdt * 9;
    if (d->logScroll < 0) d->logScroll = 0;
    d->typeChars += sdt * 260;
}

static void DrawLog(HDC h, Dash *d, RECT in)
{
    int lh = d->lhS + 1, rows = (in.bottom - in.top) / lh + 2, i, sd;
    int maxc = (in.right - in.left) / d->cwS;
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, in.right, in.bottom);
    SelectObject(h, d->fS);
    for (i = 0; i < rows && i < d->logCount; i++) {
        int idx = (d->logHead - 1 - i + LOGN * 2) % LOGN;
        int y = in.bottom - (i + 1) * lh + (int)(d->logScroll * lh);
        const char *s = d->logL[idx];
        int n = (int)strlen(s);
        COLORREF c = d->logC[idx] == 1 ? TH.hi : d->logC[idx] == 2 ? TH.alert : d->logC[idx] == 3 ? TH.dim : TH.mid;
        if (i == 0) { int tc = (int)d->typeChars; if (tc < n) n = tc; c = TH.white; }
        if (n > maxc) n = maxc;
        if (y + lh < in.top) break;
        SetTextColor(h, c);
        TextOutA(h, in.left, y, s, n);
        if (i == 0 && fmod(d->t, 0.6) < 0.35) {
            SIZE sz;
            GetTextExtentPoint32A(h, s, n, &sz);
            Box(h, in.left + sz.cx + 2, y + 2, in.left + sz.cx + 2 + d->cwS, y + lh - 1, bHi);
        }
    }
    RestoreDC(h, sd);
}

/* ------------------------------------------------------------ status matrix */
static void UpdateMatrix(Dash *d, double sdt)
{
    int i, n = (int)(sdt * 70) + 1;
    for (i = 0; i < n; i++) {
        int v = Ri(&d->rng, 100), k = Ri(&d->rng, CELLS);
        d->cell[k] = (unsigned char)(v < 45 ? 0 : v < 70 ? 1 : v < 88 ? 2 : v < 98 ? 3 : 4);
    }
}

static void DrawMatrix(HDC h, Dash *d, RECT in)
{
    int cs = IMAX(5, d->lhS * 3 / 4), g = 3, w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 4;
    int cols = w / (cs + g), rows = hh / (cs + g), x, y, ok = 0, tot = 0;
    char b[40];
    if (cols < 1 || rows < 1) return;
    for (y = 0; y < rows; y++)
        for (x = 0; x < cols; x++) {
            int k = (y * cols + x) % CELLS, v = d->cell[k];
            HBRUSH br = v == 0 ? bGrid : v == 1 ? bDim : v == 2 ? bMid : v == 3 ? bHi : bAlert;
            int px = in.left + x * (cs + g), py = in.top + y * (cs + g);
            Box(h, px, py, px + cs, py + cs, br);
            tot++;
            if (v >= 2 && v < 4) ok++;
        }
    SelectObject(h, d->fS);
    _snprintf(b, sizeof b, "ACTIVE %d/%d", ok, tot); b[39] = 0;
    T(h, in.left, in.bottom - d->lhS, TH.mid, "%s", b);
    TR(h, in.right, in.bottom - d->lhS, TH.dim, fmod(d->t, 2.0) < 1.0 ? "POLLING" : "HOLD");
}

/* ----------------------------------------------------------------- progress */
static void UpdateProg(Dash *d, double sdt)
{
    int i;
    for (i = 0; i < PROGS; i++) {
        if (d->pHold[i] > 0) { d->pHold[i] -= sdt; if (d->pHold[i] <= 0) NewProg(d, i); }
        else if (d->pStall[i] > 0) d->pStall[i] -= sdt;
        else {
            d->pVal[i] += d->pRate[i] * sdt * (0.3 + Rf(&d->rng) * 1.4);
            if (Rf(&d->rng) < sdt * 0.03) d->pStall[i] = 1 + Rf(&d->rng) * 2;
            if (d->pVal[i] >= 1) { d->pVal[i] = 1; d->pHold[i] = 1.5 + Rf(&d->rng); }
        }
    }
}

static void DrawProgress(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, rowH = d->lhS * 2 + 8, n = (in.bottom - in.top) / rowH, i, k;
    int segw = IMAX(4, d->cwS * 2 / 3), nseg = w / (segw + 2);
    int blink = fmod(d->t, 0.6) < 0.4;
    if (n > PROGS) n = PROGS;
    SelectObject(h, d->fS);
    for (i = 0; i < n; i++) {
        int y = in.top + i * rowH, lit, by = y + d->lhS + 2, bh = IMAX(3, d->lhS - 4);
        char b[24];
        COLORREF lc = TH.mid;
        const char *rt = b;
        if (d->pHold[i] > 0) { rt = "COMPLETE"; lc = TH.hi; }
        else if (d->pStall[i] > 0) { rt = blink ? "STALLED" : ""; lc = TH.alert; }
        else { _snprintf(b, sizeof b, "%3d%%", (int)(d->pVal[i] * 100)); b[23] = 0; }
        T(h, in.left, y, TH.hi, "%s", TASKS[d->pLbl[i]]);
        TR(h, in.right, y, lc, rt);
        lit = (int)(d->pVal[i] * nseg);
        for (k = 0; k < nseg; k++) {
            int x = in.left + k * (segw + 2);
            HBRUSH br = k < lit ? (d->pHold[i] > 0 ? bHi : (d->pStall[i] > 0 ? bAlert : bMid)) : bGrid;
            Box(h, x, by, x + segw, by + bh, br);
        }
    }
}

/* --------------------------------------------------------------------- bars */
static void UpdateBars(Dash *d, double sdt)
{
    int i;
    for (i = 0; i < BARS; i++) {
        if (Rf(&d->rng) < sdt * 1.6) d->barT[i] = Rf(&d->rng);
        d->bar[i] += (d->barT[i] - d->bar[i]) * IMIN(1.0, sdt * 3.5) + (Rf(&d->rng) - 0.5) * sdt * 0.6;
        d->bar[i] = CLAMP01(d->bar[i]);
        d->barPk[i] -= sdt * 0.15;
        if (d->barPk[i] < d->bar[i]) d->barPk[i] = d->bar[i];
    }
}

static void DrawBars(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 2, i, s;
    int n = w / (d->cwS * 3), bw, seg, nseg;
    if (n > BARS) n = BARS;
    if (n < 4) return;
    bw = w / n;
    seg = IMAX(2, d->lhS / 4);
    nseg = hh / (seg + 2);
    if (nseg < 3) return;
    SelectObject(h, d->fS);
    for (i = 0; i < n; i++) {
        int x = in.left + i * bw + 1, lit = (int)(d->bar[i] * nseg + 0.5), pk = (int)(d->barPk[i] * (nseg - 1) + 0.5);
        for (s = 0; s < nseg; s++) {
            int y = in.top + hh - (s + 1) * (seg + 2);
            HBRUSH br = bGrid;
            if (s < lit) br = s > nseg * 0.85 ? bAlert : s > nseg * 0.6 ? bHi : bMid;
            else if (s == pk) br = bHi;
            Box(h, x, y, x + bw - 3, y + seg, br);
        }
        T(h, x, in.bottom - d->lhS, TH.dim, "%X", (i * 7 + 3) & 15);
    }
}
