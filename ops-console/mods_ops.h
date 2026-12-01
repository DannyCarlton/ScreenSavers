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

/* -------------------------------------------------------------- call trace */
/* "Keep him talking": the phone number locks in digit by digit while three towers
   narrow the search circle down to a street corner. Numbers use the 555-01xx range
   reserved for fiction, so no real phone number is ever shown. */
#define TR_TOW 9
#define TR_DONE 16.0
#define TR_DROP 21.0
#define TR_CYCLE 24.0

static void NewTrace(Dash *d)
{
    int i, j, k;
    d->trT = 0;
    d->trSeed = Rnd(&d->rng);
    d->trDig[0] = 2 + Ri(&d->rng, 8); d->trDig[1] = Ri(&d->rng, 10); d->trDig[2] = Ri(&d->rng, 10);
    d->trDig[3] = 5; d->trDig[4] = 5; d->trDig[5] = 5; d->trDig[6] = 0; d->trDig[7] = 1;
    d->trDig[8] = Ri(&d->rng, 10); d->trDig[9] = Ri(&d->rng, 10);
    for (i = 0; i < 10; i++) d->trOrd[i] = i;
    for (i = 9; i > 0; i--) { j = Ri(&d->rng, i + 1); k = d->trOrd[i]; d->trOrd[i] = d->trOrd[j]; d->trOrd[j] = k; }
    for (i = 0; i < TR_TOW; i++) { d->trTw[i][0] = 0.06 + Rf(&d->rng) * 0.88; d->trTw[i][1] = 0.08 + Rf(&d->rng) * 0.84; }
    d->trTx = 0.25 + Rf(&d->rng) * 0.5;
    d->trTy = 0.25 + Rf(&d->rng) * 0.5;
    for (k = 0; k < 3; k++) {
        double bd = 1e9;
        int best = 0;
        for (i = 0; i < TR_TOW; i++) {
            double dx = d->trTw[i][0] - d->trTx, dy = d->trTw[i][1] - d->trTy, dd = dx * dx + dy * dy;
            if ((k > 0 && d->trAct[0] == i) || (k > 1 && d->trAct[1] == i)) continue;
            if (dd < bd) { bd = dd; best = i; }
        }
        d->trAct[k] = best;
    }
}

static void UpdateTrace(Dash *d, double sdt)
{
    d->trT += sdt;
    if (d->trT >= TR_CYCLE) NewTrace(d);
}

static void DrawTrace(HDC h, Dash *d, RECT in)
{
    static const char FMT[] = "+1 (ddd) ddd-dddd";
    int w = in.right - in.left, big = w >= d->cwM * 34, cw = big ? d->cwM : d->cwS, lh = big ? d->lhM : d->lhS;
    int top = in.top + lh + 6, bot = in.bottom - d->lhS - 4, mh = bot - top, i, k, sd, di = 0, x;
    double t = d->trT, f = IMIN(1.0, t / TR_DONE), err = 1 - Smooth(f);
    int done = t >= TR_DONE, dropped = t >= TR_DROP, locked = done ? 10 : (int)(f * 10.4);
    int tx = in.left + (int)(d->trTx * w), ty = top + (int)(d->trTy * mh), blink = fmod(d->t, 0.8) < 0.5;
    if (w < 60 || mh < 30) return;
    /* number, digit by digit */
    SelectObject(h, big ? d->fM : d->fS);
    for (i = 0, x = in.left; FMT[i]; i++, x += cw) {
        char c = FMT[i];
        COLORREF col = TH.mid;
        if (c == 'd') {
            int slot = di++, isLocked = 0;
            for (k = 0; k < locked; k++) if (d->trOrd[k] == slot) isLocked = 1;
            c = (char)('0' + (isLocked ? d->trDig[slot] : Ri(&d->rng, 10)));
            col = isLocked ? TH.hi : TH.dim;
        }
        SetTextColor(h, col);
        TextOutA(h, x, in.top, &c, 1);
    }
    SelectObject(h, d->fS);
    if (w > cw * 18 + d->cwS * 18) {
        const char *st = dropped ? "CALL DROPPED" : done ? "TRACE COMPLETE" : "KEEP HIM TALKING";
        TR(h, in.right, in.top + (lh - d->lhS) / 2, dropped ? TH.dim : done ? TH.accent : (blink ? TH.alert : TH.dim), st);
    }
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, top, in.right, bot);
    Frame(h, in.left, top, in.right, bot, pGrid);
    /* street map */
    SelectObject(h, pGrid);
    for (k = 0; k < 8; k++) {
        unsigned hs = Hash3(k, 7, d->trSeed);
        POINT p[24];
        double c0 = 0.08 + (hs % 84) / 100.0, amp = ((hs >> 8) % 100 - 50) / 900.0, ph = ((hs >> 16) % 628) / 100.0, slope = ((int)((hs >> 4) % 40) - 20) / 250.0;
        for (i = 0; i < 24; i++) {
            double s = i / 23.0, v = c0 + amp * sin(s * 5 + ph) + slope * (s - 0.5);
            if (k % 2) { p[i].x = in.left + (LONG)(s * w); p[i].y = top + (LONG)(v * mh); }
            else { p[i].x = in.left + (LONG)(v * w); p[i].y = top + (LONG)(s * mh); }
        }
        Polyline(h, p, 24);
    }
    /* towers and their range rings */
    for (i = 0; i < TR_TOW; i++) {
        int px = in.left + (int)(d->trTw[i][0] * w), py = top + (int)(d->trTw[i][1] * mh), s = IMAX(4, d->lhS / 3);
        int act = i == d->trAct[0] || i == d->trAct[1] || i == d->trAct[2];
        SelectObject(h, act && !dropped ? pMid : pDim);
        Line(h, px, py - s, px - s * 7 / 10, py + s * 6 / 10); LineTo(h, px + s * 7 / 10, py + s * 6 / 10); LineTo(h, px, py - s);
        Line(h, px, py + s * 6 / 10, px, py + s * 3 / 2);
        if (act && !dropped) {
            double dist = sqrt((double)(px - tx) * (px - tx) + (double)(py - ty) * (py - ty));
            int r = (int)(dist * (1 + err * 0.3 * sin(d->t * 1.3 + i)));
            Circle(h, px, py, IMAX(4, r), pDim, NULL);
        }
    }
    if (!dropped) {
        int R = IMAX(IMAX(8, d->lhS), (int)(IMIN(w, mh) * 0.45 * err));
        int ox = (int)(err * w * 0.12 * sin(d->trSeed % 7 + 1.0)), oy = (int)(err * mh * 0.12 * cos(d->trSeed % 5 + 1.0));
        if (!done) Circle(h, tx + ox, ty + oy, R, pMid, NULL);
        else {
            SelectObject(h, blink ? pAlert : pMid);
            Brackets(h, tx, ty, d->lhS, d->lhS / 2 + 2);
            Line(h, tx - d->lhS / 2, ty, tx + d->lhS / 2, ty);
            Line(h, tx, ty - d->lhS / 2, tx, ty + d->lhS / 2);
            T(h, tx + d->lhS + 4, ty - d->lhS / 2, TH.accent, "LOCATED");
        }
    }
    RestoreDC(h, sd);
    SelectObject(h, d->fS);
    if (dropped) T(h, in.left, in.bottom - d->lhS, TH.dim, "LINE OPEN  NO CARRIER");
    else T(h, in.left, in.bottom - d->lhS, TH.mid, "TOWERS 3/%d  ERROR %5.0f M  CALL 00:%02d", TR_TOW, 12 + 3800 * err * err, IMIN(59, (int)t + 9));
}

/* ---------------------------------------------------------- thermal floor plan */
/* A blueprint floor plan with a corridor down the middle and people (heat signatures)
   walking from room to room through the doors. */
#define TH_CY0 0.43
#define TH_CY1 0.57

static void HeatRoomBox(Dash *d, int room, double *x0, double *x1, double *y0, double *y1)
{
    int top = room < d->thN[0], r = top ? room : room - d->thN[0], row = top ? 0 : 1;
    *x0 = d->thX[row][r] + 0.025; *x1 = d->thX[row][r + 1] - 0.025;
    *y0 = top ? 0.05 : TH_CY1 + 0.05; *y1 = top ? TH_CY0 - 0.05 : 0.95;
}

static double HeatDoor(Dash *d, int room) { int top = room < d->thN[0]; return d->thDoor[top ? 0 : 1][top ? room : room - d->thN[0]]; }

static void HeatPoint(Dash *d, int room, double *x, double *y)
{
    double x0, x1, y0, y1;
    HeatRoomBox(d, room, &x0, &x1, &y0, &y1);
    *x = x0 + Rf(&d->rng) * (x1 - x0);
    *y = y0 + Rf(&d->rng) * (y1 - y0);
}

static void NewFloor(Dash *d)
{
    int row, i, n;
    d->thSeed = Rnd(&d->rng);
    d->thFloor = 2 + Ri(&d->rng, 9);
    for (row = 0; row < 2; row++) {
        n = d->thN[row] = 3 + Ri(&d->rng, 3);
        d->thX[row][0] = 0;
        for (i = 1; i < n; i++) d->thX[row][i] = (i + (Rf(&d->rng) - 0.5) * 0.5) / n;
        d->thX[row][n] = 1;
        for (i = 0; i < n; i++) {
            double a = d->thX[row][i], b = d->thX[row][i + 1];
            d->thDoor[row][i] = a + (b - a) * (0.3 + Rf(&d->rng) * 0.4);
        }
    }
    for (i = 0; i < NHEAT; i++) {
        Heat *p = &d->th[i];
        p->room = Ri(&d->rng, d->thN[0] + d->thN[1]);
        HeatPoint(d, p->room, &p->x, &p->y);
        p->np = p->ip = 0;
        p->wait = Rf(&d->rng) * 3;
        p->temp = 36.4 + Rf(&d->rng) * 1.0;
    }
}

static void UpdateThermal(Dash *d, double sdt)
{
    int i, nr = d->thN[0] + d->thN[1];
    for (i = 0; i < NHEAT; i++) {
        Heat *p = &d->th[i];
        if (p->ip < p->np) {
            double dx = p->px[p->ip] - p->x, dy = p->py[p->ip] - p->y, dd = sqrt(dx * dx + dy * dy), step = sdt * 0.09;
            if (dd <= step) { p->x = p->px[p->ip]; p->y = p->py[p->ip]; p->ip++; }
            else { p->x += dx / dd * step; p->y += dy / dd * step; }
            continue;
        }
        p->wait -= sdt;
        if (p->wait > 0) continue;
        p->wait = 1.5 + Rf(&d->rng) * 4;
        p->np = p->ip = 0;
        if (Rf(&d->rng) < 0.4) {
            int to = Ri(&d->rng, nr), fromTop = p->room < d->thN[0], toTop = to < d->thN[0];
            double dfx = HeatDoor(d, p->room), dtx = HeatDoor(d, to), mid = (TH_CY0 + TH_CY1) / 2;
            if (to == p->room) continue;
            p->px[0] = dfx; p->py[0] = fromTop ? TH_CY0 - 0.03 : TH_CY1 + 0.03;
            p->px[1] = dfx; p->py[1] = mid;
            p->px[2] = dtx; p->py[2] = mid;
            p->px[3] = dtx; p->py[3] = toTop ? TH_CY0 - 0.03 : TH_CY1 + 0.03;
            HeatPoint(d, to, &p->px[4], &p->py[4]);
            p->np = 5;
            p->room = to;
        } else {
            HeatPoint(d, p->room, &p->px[0], &p->py[0]);
            p->np = 1;
        }
    }
}

static void DrawThermal(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 4, colW = d->cwS * 17;
    int wide = w - colW > hh * 1.3, aw = wide ? w - colW : w, pw, ph, L, Tp, row, i, k, gap;
    double dw = 0.045;
    if (aw < 60 || hh < 40) return;
    pw = IMIN(aw - 4, (int)(hh * 1.7));
    ph = (int)(pw / 1.7);
    L = in.left + (aw - pw) / 2;
    Tp = in.top + (hh - ph) / 2;
    gap = IMAX(2, d->lhS / 6);
#define PX(v) (L + (int)((v) * pw))
#define PY(v) (Tp + (int)((v) * ph))
#define WALL(x0, y0, x1, y1) do { SelectObject(h, pDim); Line(h, PX(x0), PY(y0), PX(x1), PY(y1)); \
        SelectObject(h, pGrid); if ((y0) == (y1)) Line(h, PX(x0), PY(y0) + gap, PX(x1), PY(y1) + gap); \
        else Line(h, PX(x0) + gap, PY(y0), PX(x1) + gap, PY(y1)); } while (0)
    /* outer shell, corridor ends left open */
    WALL(0, 0, 1, 0); WALL(0, 1, 1, 1);
    WALL(0, 0, 0, TH_CY0); WALL(0, TH_CY1, 0, 1);
    WALL(1, 0, 1, TH_CY0); WALL(1, TH_CY1, 1, 1);
    for (row = 0; row < 2; row++) {
        double wy = row ? TH_CY1 : TH_CY0, ya = row ? TH_CY1 : 0, yb = row ? 1 : TH_CY0, cur = 0;
        int n = d->thN[row];
        for (i = 0; i < n; i++) {
            double dx = d->thDoor[row][i];
            WALL(cur, wy, dx - dw / 2, wy);
            cur = dx + dw / 2;
            if (i > 0) WALL(d->thX[row][i], ya, d->thX[row][i], yb);
            /* furniture */
            for (k = 0; k < 2; k++) {
                unsigned hs = Hash3(row * 8 + i, k, d->thSeed);
                double a = d->thX[row][i], b = d->thX[row][i + 1], half = (b - a) / 2, fx = a + k * half + 0.02 + (hs % 100) / 100.0 * IMAX(0.0, half - 0.1);
                double fy = ya + 0.06 + ((hs >> 8) % 100) / 100.0 * (yb - ya - 0.2);
                Frame(h, PX(fx), PY(fy), PX(fx + 0.06), PY(fy + 0.07), pGrid);
            }
            if (PX(d->thX[row][i + 1]) - PX(d->thX[row][i]) > d->cwS * 7) {
                SelectObject(h, d->fS);
                T(h, PX(d->thX[row][i]) + gap + 3, row ? PY(1) - d->lhS - gap - 2 : PY(0) + gap + 2, TH.dim, "RM %d%02d", d->thFloor, row * 10 + i + 1);
            }
        }
        WALL(cur, wy, 1, wy);
    }
    /* heat signatures */
    SelectObject(h, d->fS);
    for (i = 0; i < NHEAT; i++) {
        Heat *p = &d->th[i];
        int x = PX(p->x), y = PY(p->y), r = IMAX(3, ph / 45), pulse = (int)(r * (2.2 + 0.4 * sin(d->t * 3 + i)));
        Circle(h, x, y, pulse, pDim, NULL);
        Circle(h, x, y, r, pAlert, NULL);
        Box(h, x - 1, y - 1, x + 2, y + 2, bAlert);
        if (ph > d->lhS * 12) T(h, x + pulse + 2, y - d->lhS / 2, TH.mid, "H%d", i + 1);
    }
#undef WALL
#undef PX
#undef PY
    if (wide) {
        int x = in.right - colW + d->cwS, y = in.top + 2;
        SelectObject(h, pGrid);
        Line(h, in.right - colW, in.top, in.right - colW, in.bottom - d->lhS - 4);
        T(h, x, y, TH.hi, "SIG  ROOM  TEMP"); y += d->lhS + 4;
        for (i = 0; i < NHEAT && y + d->lhS < in.bottom - d->lhS - 4; i++, y += d->lhS + 2) {
            Heat *p = &d->th[i];
            int top = p->room < d->thN[0];
            if (p->ip < p->np && p->np > 1) T(h, x, y, TH.mid, "H%d   HALL  %4.1fC", i + 1, p->temp);
            else T(h, x, y, TH.mid, "H%d   %d%02d   %4.1fC", i + 1, d->thFloor, (top ? 0 : 10) + (top ? p->room : p->room - d->thN[0]) + 1, p->temp);
        }
    }
    T(h, in.left, in.bottom - d->lhS, TH.mid, "SIGNATURES %d  FLOOR %d  AMBIENT %4.1fC", NHEAT, d->thFloor, 21.2 + 0.3 * sin(d->t * 0.2));
}

/* ------------------------------------------------------------ ground track */
/* Mission-control style flat map with satellite ground tracks and a GO / NO-GO poll. */
#define OB_N 3
static const char *OB_POS[] = { "FLIGHT", "RETRO", "FIDO", "GUIDANCE", "SURGEON", "EECOM", "GNC", "TELMU",
                                "CONTROL", "PROCEDURES", "INCO", "FAO", "NETWORK", "RECOVERY" };
#define NOBPOS ((int)(sizeof OB_POS / sizeof *OB_POS))
#define OB_POLL0 2.0
#define OB_STEP 1.1
#define OB_CYCLE (OB_POLL0 + NOBPOS * OB_STEP + 14.0)

static void InitOrbit(Dash *d)
{
    int k;
    for (k = 0; k < OB_N; k++) {
        d->obInc[k] = (28 + Rf(&d->rng) * 55) * D2R;
        d->obPh[k] = Rf(&d->rng) * 2 * PI;
        d->obLon0[k] = Rf(&d->rng) * 360 - 180;
        d->obSpd[k] = 0.16 + Rf(&d->rng) * 0.1;
    }
    d->obPoll = 0;
}

static void UpdateOrbit(Dash *d, double sdt)
{
    d->obT += sdt;
    d->obPT += sdt;
    if (d->obPT >= OB_CYCLE) { d->obPT = 0; d->obPoll++; }
}

static void OrbitLL(Dash *d, int k, double u, double *lat, double *lon)
{
    double i = d->obInc[k];
    *lat = asin(sin(i) * sin(u)) / D2R;
    *lon = WrapDeg(d->obLon0[k] + atan2(cos(i) * sin(u), cos(u)) / D2R - 22.5 * u / (2 * PI));
}

static void DrawOrbit(HDC h, Dash *d, RECT in)
{
    int w = in.right - in.left, hh = in.bottom - in.top, colW = d->cwS * 20, wide = w - colW > hh * 1.5;
    int aw = wide ? w - colW : w, ah = hh - d->lhS - 4, mw, mh, L, Tp, c, i, k, sd;
    POINT pts[200];
    if (aw < 80 || ah < 40) return;
    mw = IMIN(aw, ah * 2); mh = mw / 2; L = in.left + (aw - mw) / 2; Tp = in.top + (ah - mh) / 2;
#define MX(lon) (L + (int)(((lon) + 180) / 360.0 * mw))
#define MY(lat) (Tp + (int)((90 - (lat)) / 180.0 * mh))
    sd = SaveDC(h);
    IntersectClipRect(h, L, Tp, L + mw + 1, Tp + mh + 1);
    SelectObject(h, pGrid);
    for (k = -150; k <= 180; k += 30) Line(h, MX(k), Tp, MX(k), Tp + mh);
    for (k = -60; k <= 60; k += 30) Line(h, L, MY(k), L + mw, MY(k));
    Frame(h, L, Tp, L + mw + 1, Tp + mh + 1, pDim);
    SelectObject(h, pDim);
    for (c = 0; c < NCOAST; c++) {
        const CoastPoly *cp = &COAST[c];
        int n = 0, segs = cp->closed ? cp->n + 1 : cp->n;
        double plon = 0;
        for (i = 0; i < segs; i++) {
            double lon = cp->p[i % cp->n][0], lat = cp->p[i % cp->n][1];
            if (n && fabs(lon - plon) > 180) { if (n > 1) Polyline(h, pts, n); n = 0; }
            pts[n].x = MX(lon); pts[n].y = MY(lat); n++;
            plon = lon;
            if (n == 200) { Polyline(h, pts, n); pts[0] = pts[n - 1]; n = 1; }
        }
        if (n > 1) Polyline(h, pts, n);
    }
    /* ground tracks: past solid, next pass faint */
    SelectObject(h, d->fS);
    for (k = 0; k < OB_N; k++) {
        double u0 = d->obPh[k] + d->obSpd[k] * d->obT, lat, lon, plon = 0;
        int pass;
        for (pass = 0; pass < 2; pass++) {
            int n = 0;
            SelectObject(h, pass ? pGrid : pDim);
            for (i = 0; i <= 160; i++) {
                double u = pass ? u0 + i / 160.0 * PI : u0 - (160 - i) / 160.0 * 2.4 * PI;
                OrbitLL(d, k, u, &lat, &lon);
                if (n && fabs(lon - plon) > 180) { if (n > 1) Polyline(h, pts, n); n = 0; }
                pts[n].x = MX(lon); pts[n].y = MY(lat); n++;
                plon = lon;
            }
            if (n > 1) Polyline(h, pts, n);
        }
        OrbitLL(d, k, u0, &lat, &lon);
        {
            int x = MX(lon), y = MY(lat), s = IMAX(3, d->lhS / 4);
            int rx = (int)(16.0 / 360 * mw / IMAX(0.35, cos(lat * D2R))), ry = (int)(16.0 / 180 * mh);
            SelectObject(h, GetStockObject(NULL_BRUSH));
            SelectObject(h, k == 0 ? pMid : pDim);
            Ellipse(h, x - rx, y - ry, x + rx, y + ry);
            Frame(h, x - s, y - s, x + s + 1, y + s + 1, pHi);
            T(h, x + s + 3, y - d->lhS - 1, k == 0 ? TH.hi : TH.mid, "SAT-%d", k + 1);
        }
    }
    RestoreDC(h, sd);
#undef MX
#undef MY
    {
        double lat, lon;
        OrbitLL(d, 0, d->obPh[0] + d->obSpd[0] * d->obT, &lat, &lon);
        T(h, in.left, in.bottom - d->lhS, TH.mid, "SAT-1  LAT %+05.1f  LON %+06.1f  ALT %3d KM", lat, lon, 405 + (int)(8 * sin(d->obT * 0.3)));
    }
    if (wide) {
        int x = in.right - colW + d->cwS * 2, y = in.top + 2, lh = d->lhS + 2, n = (int)((d->obPT - OB_POLL0) / OB_STEP);
        double tleft = OB_CYCLE - d->obPT;
        SelectObject(h, pGrid);
        Line(h, in.right - colW + d->cwS / 2, in.top, in.right - colW + d->cwS / 2, in.bottom);
        if (n < NOBPOS) T(h, x, y, fmod(d->t, 0.8) < 0.5 ? TH.hi : TH.dim, "GO / NO-GO POLL");
        else T(h, x, y, TH.accent, "ALL STATIONS GO");
        y += lh + 2;
        for (i = 0; i < NOBPOS && y + lh * 2 < in.bottom; i++, y += lh) {
            int go = i < n;
            T(h, x, y, go ? TH.mid : TH.dim, "%-11s %s", OB_POS[i], go ? "GO" : (i == n ? "..." : "--"));
        }
        if (n >= NOBPOS && y + lh <= in.bottom) T(h, x, y + 2, TH.hi, "T-00:00:%02d", IMAX(0, (int)tleft - 2));
    }
}

/* ------------------------------------------------------------- storm radar */
/* Weather radar drawn as contour lines (no filled colour), with a hook-echo supercell,
   storm-track arrows and a rotation marker. */
#define ST_N 8
#define ST_G 44

static void NewStormCell(Dash *d, int k, int anywhere)
{
    double a = anywhere ? Rf(&d->rng) * 2 * PI : PI * 1.25 + (Rf(&d->rng) - 0.5) * 1.4, r = anywhere ? Rf(&d->rng) * 0.8 : 0.95;
    d->stCx[k] = cos(a) * r;
    d->stCy[k] = sin(a) * r;
    d->stA[k] = 0.35 + Rf(&d->rng) * 0.45;
    d->stS[k] = 0.07 + Rf(&d->rng) * 0.1;
    d->stId[k] = Ri(&d->rng, 26) * 10 + Ri(&d->rng, 10);
}

static void InitStorm(Dash *d)
{
    int k;
    double a = (30 + Rf(&d->rng) * 40) * D2R;
    d->stVx = cos(a) * 0.022;
    d->stVy = sin(a) * 0.022;
    for (k = 0; k < ST_N; k++) NewStormCell(d, k, 1);
    for (k = 2; k < ST_N; k++) {
        /* a squall band trailing the main cells */
        double off = (k - 4.5) * 0.13;
        d->stCx[k] = d->stCx[1] - d->stVy / 0.022 * off; d->stCy[k] = d->stCy[1] + d->stVx / 0.022 * off;
    }
    d->stA[0] = 1.0; d->stS[0] = 0.2; d->stA[1] = 0.8; d->stS[1] = 0.15;
}

static void UpdateStorm(Dash *d, double sdt)
{
    int k;
    d->stSweep = fmod(d->stSweep + sdt * 50, 360.0);
    for (k = 0; k < ST_N; k++) {
        d->stCx[k] += (d->stVx + 0.004 * sin(d->t * 0.1 + k)) * sdt;
        d->stCy[k] += d->stVy * sdt;
        if (d->stCx[k] * d->stCx[k] + d->stCy[k] * d->stCy[k] > 1.25) {
            NewStormCell(d, k, 0);
            d->stCx[k] = -d->stVx / 0.022 * 0.95; d->stCy[k] = -d->stVy / 0.022 * 0.95;
            if (k == 0) { d->stA[0] = 1.0; d->stS[0] = 0.2; }
        }
    }
}

static double StormVal(Dash *d, double x, double y)
{
    double v = 0, ux = d->stVx / 0.022, uy = d->stVy / 0.022;
    int k;
    for (k = 0; k < ST_N; k++) {
        double dx = x - d->stCx[k], dy = y - d->stCy[k], s2 = d->stS[k] * d->stS[k];
        v += d->stA[k] * exp(-(dx * dx + dy * dy) / s2);
        if (k == 0) {
            /* forward-flank lobe, plus a hook curling round the rear flank */
            double s = d->stS[0], fx = d->stCx[0] + ux * s * 0.4 + uy * s * 1.3, fy = d->stCy[0] + uy * s * 0.4 - ux * s * 1.3;
            int q;
            dx = x - fx; dy = y - fy; v += 0.6 * exp(-(dx * dx + dy * dy) / (s2 * 1.4));
            for (q = 0; q < 5; q++) {
                double a = (100 + q * 38) * D2R, hr = s * (1.05 - q * 0.08);
                double hx = d->stCx[0] + (-ux * cos(a) + uy * sin(a)) * hr, hy = d->stCy[0] + (-uy * cos(a) - ux * sin(a)) * hr;
                dx = x - hx; dy = y - hy; v += (0.55 - q * 0.07) * exp(-(dx * dx + dy * dy) / (s2 * 0.06));
            }
        }
    }
    if (v > 0.12) v += 0.09 * sin(x * 23 + y * 9 + d->t * 0.05) * sin(y * 19 - x * 13);
    return v;
}

static void DrawStorm(HDC h, Dash *d, RECT in)
{
    static double g[ST_G + 1][ST_G + 1];
    static const double LV[3] = { 0.22, 0.5, 1.0 };
    int w = in.right - in.left, hh = in.bottom - in.top - d->lhS - 2, rad = IMIN(w, hh) / 2 - 4, cx = in.left + w / 2, cy = in.top + hh / 2 + 2;
    int i, j, k, lv, sd;
    double cell = 2.0 / ST_G;
    if (rad < 20) return;
    for (k = 1; k <= 4; k++) Circle(h, cx, cy, rad * k / 4, k == 4 ? pDim : pGrid, NULL);
    SelectObject(h, pGrid);
    for (k = 0; k < 12; k++) {
        double a = k * 30 * D2R;
        Line(h, cx + (int)(sin(a) * rad * 0.94), cy - (int)(cos(a) * rad * 0.94), cx + (int)(sin(a) * rad), cy - (int)(cos(a) * rad));
    }
    for (j = 0; j <= ST_G; j++) for (i = 0; i <= ST_G; i++) g[j][i] = StormVal(d, -1 + i * cell, -1 + j * cell);
    sd = SaveDC(h);
    for (lv = 0; lv < 3; lv++) {
        SelectObject(h, lv == 0 ? pDim : lv == 1 ? pMid : pAlert);
        for (j = 0; j < ST_G; j++)
            for (i = 0; i < ST_G; i++) {
                double x0 = -1 + i * cell, y0 = -1 + j * cell, L = LV[lv], e[4][2], v[4];
                int c = 0, n = 0, q;
                if ((x0 + cell / 2) * (x0 + cell / 2) + (y0 + cell / 2) * (y0 + cell / 2) > 0.98) continue;
                v[0] = g[j][i]; v[1] = g[j][i + 1]; v[2] = g[j + 1][i + 1]; v[3] = g[j + 1][i];
                for (q = 0; q < 4; q++) if (v[q] > L) c |= 1 << q;
                if (c == 0 || c == 15) continue;
                for (q = 0; q < 4; q++) {
                    int a = q, b = (q + 1) % 4;
                    if ((v[a] > L) != (v[b] > L)) {
                        double tt = (L - v[a]) / (v[b] - v[a]);
                        double ax = q == 1 || q == 2 ? 1 : 0, ay = q >= 2 ? 1 : 0;
                        double bx = b == 1 || b == 2 ? 1 : 0, by = b >= 2 ? 1 : 0;
                        e[n][0] = x0 + (ax + (bx - ax) * tt) * cell;
                        e[n][1] = y0 + (ay + (by - ay) * tt) * cell;
                        n++;
                    }
                }
                for (q = 0; q + 1 < n; q += 2)
                    Line(h, cx + (int)(e[q][0] * rad), cy + (int)(e[q][1] * rad), cx + (int)(e[q + 1][0] * rad), cy + (int)(e[q + 1][1] * rad));
            }
    }
    RestoreDC(h, sd);
    /* sweep */
    for (k = 0; k < 6; k++) {
        double a = (d->stSweep - (5 - k) * 3) * D2R;
        SelectObject(h, k == 5 ? pMid : pRamp[2 + k]);
        Line(h, cx, cy, cx + (int)(sin(a) * rad), cy - (int)(cos(a) * rad));
    }
    /* track arrows for the two strongest cells */
    SelectObject(h, d->fS);
    for (k = 0; k < 2; k++) {
        int x = cx + (int)(d->stCx[k] * rad), y = cy + (int)(d->stCy[k] * rad), s;
        double ux = d->stVx / 0.022, uy = d->stVy / 0.022;
        if (d->stCx[k] * d->stCx[k] + d->stCy[k] * d->stCy[k] > 0.8) continue;
        if (k == 1 && fabs(d->stCx[1] - d->stCx[0]) * rad < d->cwS * 10 && fabs(d->stCy[1] - d->stCy[0]) * rad < d->lhS * 2) continue;
        SelectObject(h, pDim);
        Line(h, x, y, x + (int)(ux * rad * 0.3), y + (int)(uy * rad * 0.3));
        for (s = 1; s <= 3; s++) {
            int tx = x + (int)(ux * rad * 0.1 * s), ty = y + (int)(uy * rad * 0.1 * s);
            Line(h, tx - (int)(uy * 4), ty + (int)(ux * 4), tx + (int)(uy * 4), ty - (int)(ux * 4));
        }
        T(h, x + 8, y + 4, TH.mid, "%c%d %dKT", 'A' + d->stId[k] / 10, d->stId[k] % 10, 24 + (int)(d->stA[k] * 12));
        if (k == 0) {
            int hx = cx + (int)((d->stCx[0] - ux * d->stS[0] * 0.6 - uy * d->stS[0] * 0.9) * rad);
            int hy = cy + (int)((d->stCy[0] - uy * d->stS[0] * 0.6 + ux * d->stS[0] * 0.9) * rad);
            int blink = fmod(d->t, 0.9) < 0.55;
            Circle(h, hx, hy, IMAX(5, d->lhS / 2), blink ? pAlert : pDim, NULL);
            if (blink) T(h, hx - d->cwS * 9, hy + d->lhS / 2 + 2, TH.alert, "ROTATION");
        }
    }
    T(h, in.left, in.bottom - d->lhS, TH.mid, "RNG 230 KM  TILT 0.5");
    {
        char b[24];
        _snprintf(b, sizeof b, "AZ %03d", (int)d->stSweep); b[23] = 0;
        TR(h, in.right, in.bottom - d->lhS, TH.mid, b);
    }
}
