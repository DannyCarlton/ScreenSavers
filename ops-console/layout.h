/* Layout engine: templates, module assignment, transitions, header/ticker, render */

#ifndef RECONF_SECONDS
#define RECONF_SECONDS 0.7 /* pause between layouts */
#endif

typedef struct { int n; signed char r[7][4]; } Tmpl;

/* landscape templates on a 12 x 8 grid */
static const Tmpl TL[] = {
    { 7, { {0,0,3,5},{0,5,3,3},{3,0,6,5},{3,5,4,3},{7,5,2,3},{9,0,3,4},{9,4,3,4} } },
    { 5, { {0,0,7,8},{7,0,5,3},{7,3,5,2},{7,5,2,3},{9,5,3,3} } },
    { 5, { {5,0,7,6},{5,6,7,2},{0,0,5,3},{0,3,5,3},{0,6,5,2} } },
    { 6, { {0,0,6,5},{6,0,6,5},{0,5,3,3},{3,5,3,3},{6,5,3,3},{9,5,3,3} } },
    { 5, { {0,0,4,3},{4,0,4,3},{8,0,4,3},{0,3,8,5},{8,3,4,5} } },
    { 6, { {0,0,4,4},{4,0,4,4},{8,0,4,4},{0,4,4,4},{4,4,4,4},{8,4,4,4} } },
    { 5, { {3,0,6,8},{0,0,3,4},{0,4,3,4},{9,0,3,3},{9,3,3,5} } },
    { 5, { {0,0,8,5},{8,0,4,5},{0,5,5,3},{5,5,3,3},{8,5,4,3} } },
    { 6, { {0,0,9,6},{0,6,5,2},{5,6,4,2},{9,0,3,3},{9,3,3,3},{9,6,3,2} } },
    { 5, { {0,0,4,8},{4,0,4,5},{4,5,4,3},{8,0,4,3},{8,3,4,5} } },
};
#define NTL ((int)(sizeof TL / sizeof *TL))
/* portrait templates on an 8 x 12 grid */
static const Tmpl TP[] = {
    { 4, { {0,0,8,6},{0,6,4,3},{4,6,4,3},{0,9,8,3} } },
    { 4, { {0,0,8,3},{0,3,8,6},{0,9,4,3},{4,9,4,3} } },
    { 4, { {0,0,4,4},{4,0,4,4},{0,4,8,5},{0,9,8,3} } },
    { 3, { {0,0,8,4},{0,4,8,4},{0,8,8,4} } },
};
#define NTP ((int)(sizeof TP / sizeof *TP))

static const int HEROES[] = { M_GLOBE, M_RING, M_CLOUD, M_CITY, M_NET, M_RADAR, M_DNA,
                              M_TRACE, M_THERMAL, M_ORBIT, M_STORM, M_MOLECULE, M_SONAR };

static int Portrait(Dash *d) { return (d->rc.bottom - d->rc.top) > (d->rc.right - d->rc.left) * 1.05; }
static int Margin(Dash *d) { return IMAX(4, (d->rc.right - d->rc.left) / 170); }
static int HeaderH(Dash *d) { return IMAX(d->lhL + 10, (d->rc.bottom - d->rc.top) / 18); }
static int TickerH(Dash *d) { return d->lhS + 10; }

static int Fits(Dash *d, int m, int w, int h, double slack)
{
    double a = (double)w / IMAX(1, h);
    return w * slack >= MI[m].minW * d->cwS && h * slack >= MI[m].minH * d->lhS &&
           (slack > 1 || (a >= MI[m].amin && a <= MI[m].amax));
}

/* Every panel type belongs to exactly one monitor, so no panel ever appears on two screens.
   1 monitor: all panels. 2: Operations + half of Engineering / Lab + the other half.
   3: one group each. 4 or more: the panel list is cut into equal runs, one per monitor. */
static int PanelOwner(int m, int nMon)
{
    if (nMon <= 1) return 0;
    if (nMon == 2) return ModStation(m) < 2 ? ModStation(m) : m % 2;
    if (nMon == 3) return ModStation(m);
    return m * nMon / NMOD;
}

static void SetPool(Dash *d, int monIdx, int nMon)
{
    int m;
    d->npool = 0;
    d->monIdx = monIdx;
    for (m = 0; m < NMOD; m++)
        if (PanelOwner(m, nMon) == monIdx) d->pool[d->npool++] = m;
    d->station = nMon <= 1 || !d->npool ? -1 : ModStation(d->pool[0]);
}

static void AssignModules(Dash *d)
{
    int used[NMOD], order[MAXSLOT], i, j, k, pass;
    long total = 0;
    int W = d->rc.right - d->rc.left, H = d->rc.bottom - d->rc.top;
    memset(used, 0, sizeof used);
    for (i = 0; i < d->ns; i++) {
        order[i] = i;
        total += (long)(d->slot[i].r.right - d->slot[i].r.left) * (d->slot[i].r.bottom - d->slot[i].r.top);
    }
    for (i = 0; i < d->ns; i++)
        for (j = i + 1; j < d->ns; j++) {
            RECT a = d->slot[order[i]].r, b = d->slot[order[j]].r;
            if ((long)(b.right - b.left) * (b.bottom - b.top) > (long)(a.right - a.left) * (a.bottom - a.top)) { k = order[i]; order[i] = order[j]; order[j] = k; }
        }
    for (i = 0; i < d->ns; i++) {
        Slot *s = &d->slot[order[i]];
        int w = s->r.right - s->r.left, h = s->r.bottom - s->r.top, best = -1;
        double bs = -1e9, cx = (s->r.left + s->r.right) / 2.0 - d->rc.left, cy = (s->r.top + s->r.bottom) / 2.0 - d->rc.top;
        int hero = (double)w * h >= total * 0.2;
        /* only this monitor's own panels; a second pass relaxes the size/shape fit */
        for (pass = 0; pass < 2 && best < 0; pass++) {
            for (k = 0; k < d->npool; k++) {
                int m = d->pool[k];
                double sc;
                if (used[m]) continue;
                if (!Fits(d, m, w, h, pass == 1 ? 1.35 : 1.0)) continue;
                sc = Rf(&d->rng);
                if (hero) sc += MI[m].hero ? 2.5 : 0; else sc -= MI[m].hero ? 1.5 : 0;
                if (d->prevX[m] > -1e8 && fabs(cx - d->prevX[m]) < W * 0.18 && fabs(cy - d->prevY[m]) < H * 0.2) sc -= 3;
                if (sc > bs) { bs = sc; best = m; }
            }
        }
        s->mod = best;
        s->title = Ri(&d->rng, 3);
        if (best >= 0) used[best] = 1;
    }
    for (k = 0; k < NMOD; k++) d->prevX[k] = -1e9;
    for (i = 0; i < d->ns; i++)
        if (d->slot[i].mod >= 0) {
            d->prevX[d->slot[i].mod] = (d->slot[i].r.left + d->slot[i].r.right) / 2.0 - d->rc.left;
            d->prevY[d->slot[i].mod] = (d->slot[i].r.top + d->slot[i].r.bottom) / 2.0 - d->rc.top;
        }
    /* header follows the module in the biggest slot */
    if (d->ns && d->slot[order[0]].mod >= 0) d->hdrStation = ModStation(d->slot[order[0]].mod);
    else d->hdrStation = d->station < 0 ? 0 : d->station;
}

static void BuildLayout(Dash *d)
{
    int x0 = d->rc.left, y0 = d->rc.top, W = d->rc.right - d->rc.left, H = d->rc.bottom - d->rc.top;
    int m = Margin(d), i, top, bot, left, right, GX, GY, nt;
    const Tmpl *tp;
    d->layouts++;
    if (d->mini) {
        int k, best = d->slot[0].mod;
        for (k = 0; k < 10 && best == d->slot[0].mod; k++) best = HEROES[Ri(&d->rng, (int)(sizeof HEROES / sizeof *HEROES))];
        d->ns = 1;
        SetRect(&d->slot[0].r, x0 + 2, y0 + 2, x0 + W - 2, y0 + H - 2);
        d->slot[0].mod = best;
        d->slot[0].title = Ri(&d->rng, 3);
        d->hdrPos = 0; d->tkPos = 0;
        return;
    }
    if (Portrait(d)) { tp = TP; nt = NTP; GX = 8; GY = 12; }
    else { tp = TL; nt = NTL; GX = 12; GY = 8; }
    {
        /* prefer layouts with no more slots than this monitor has panels */
        int ok[16], nok = 0, j;
        for (j = 0; j < nt && nok < 16; j++) if (tp[j].n <= d->npool && j != d->tmpl) ok[nok++] = j;
        if (nok) i = ok[Ri(&d->rng, nok)];
        else {
            i = Ri(&d->rng, nt);
            if (i == d->tmpl && nt > 1) i = (i + 1 + Ri(&d->rng, nt - 1)) % nt;
        }
    }
    d->tmpl = i;
    tp = &tp[i];
    d->hdrPos = Ri(&d->rng, 2);
    d->tkPos = Ri(&d->rng, 3) != 0;
    top = y0 + m; bot = y0 + H - m; left = x0 + m; right = x0 + W - m;
    if (d->hdrPos == 0) top += HeaderH(d); else bot -= HeaderH(d);
    if (d->tkPos) { if (d->hdrPos == 0) bot -= TickerH(d); else top += TickerH(d); }
    /* randomly mirror the template so the same layout can appear flipped */
    {
        int flip = Ri(&d->rng, 2);
        d->ns = tp->n;
        for (i = 0; i < tp->n; i++) {
            int gx = tp->r[i][0], gy = tp->r[i][1], gw = tp->r[i][2], gh = tp->r[i][3];
            Slot *s = &d->slot[i];
            if (flip) gx = GX - gx - gw;
            s->r.left = left + gx * (right - left) / GX + (gx > 0 ? m / 2 : 0);
            s->r.right = left + (gx + gw) * (right - left) / GX - (gx + gw < GX ? m - m / 2 : 0);
            s->r.top = top + gy * (bot - top) / GY + (gy > 0 ? m / 2 : 0);
            s->r.bottom = top + (gy + gh) * (bot - top) / GY - (gy + gh < GY ? m - m / 2 : 0);
        }
    }
    AssignModules(d);
}

static void StartOpening(Dash *d)
{
    int i;
    d->phase = 3;
    d->phaseT = 0;
    for (i = 0; i < d->ns; i++) { d->slot[i].open = 0; d->slot[i].delay = Rf(&d->rng) * 0.45; d->slot[i].age = 0; }
}

/* ------------------------------------------------------------------ init */
static void DashInit(Dash *d, RECT rc, int mini, unsigned seed, HDC ref)
{
    int i, H = rc.bottom - rc.top;
    int s, m, l;
    memset(d, 0, sizeof *d);
    d->rc = rc;
    d->mini = mini;
    d->active = 1;
    d->rng = Hash3((int)seed, (int)(seed >> 11) + 7, 0x9E3779B9u) | 1;
    d->station = -1;
    d->tmpl = -1;
    for (i = 0; i < 8; i++) Rnd(&d->rng);
    if (mini) { s = IMAX(8, H / 13); m = s + 2; l = s + 3; }
    else {
        int B = (int)(sqrt((double)(rc.right - rc.left) * H) * 0.75); /* area-based so portrait monitors are not oversized */
        if (B > H) B = H;
        s = IMAX(10, B / 76); m = IMAX(12, B / 52); l = IMAX(16, B / 32);
    }
    d->fS = MkFont(s, 0);
    d->fM = MkFont(m, 0);
    d->fL = MkFont(l, 1);
    Measure(ref, d->fS, &d->cwS, &d->lhS);
    {
        static const char M40[] = "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM";
        SIZE sz;
        HGDIOBJ o = SelectObject(ref, d->fS);
        GetTextExtentPoint32A(ref, M40, 40, &sz);
        SelectObject(ref, o);
        d->advS = sz.cx > 0 ? sz.cx / 40.0 : d->cwS;
    }
    Measure(ref, d->fM, &d->cwM, &d->lhM);
    Measure(ref, d->fL, &d->cwL, &d->lhL);
    {
        int tw = IMAX(3, d->lhS / 3);
        d->pThG = CreatePen(PS_SOLID, tw, TH.grid);
        d->pThM = CreatePen(PS_SOLID, tw, TH.mid);
        d->pThA = CreatePen(PS_SOLID, tw, TH.alert);
        d->pThH = CreatePen(PS_SOLID, tw, TH.hi);
    }
    d->hdrCode = Ri(&d->rng, NCODES);
    d->hdrNode = Ri(&d->rng, 90) + 10;
    for (i = 0; i < 40; i++) LogAdd(d);
    d->typeChars = 999;
    d->logScroll = 0;
    for (i = 0; i < HEXN; i++) d->hexB[i] = (unsigned char)Ri(&d->rng, 256);
    d->hexAddr = Rnd(&d->rng) & 0xFFF0;
    d->gdur = 3 + Rf(&d->rng) * 4;
    d->rotLon = Rf(&d->rng) * 360 - 180;
    d->tilt = 18;
    d->zoom = 1;
    PickTarget(d);
    for (i = 0; i < NODES; i++) RandomLand(d, &d->nLat[i], &d->nLon[i]);
    for (i = 0; i < ARCS; i++) {
        d->aA[i] = Ri(&d->rng, NODES);
        do d->aB[i] = Ri(&d->rng, NODES); while (d->aB[i] == d->aA[i]);
        d->aP[i] = Rf(&d->rng);
        d->aSpd[i] = 0.12 + Rf(&d->rng) * 0.3;
    }
    for (i = 0; i < BLIPS; i++) { d->bAng[i] = Rf(&d->rng) * 360; d->bR[i] = 0.15 + Rf(&d->rng) * 0.8; d->bId[i] = Ri(&d->rng, 100); }
    for (i = 0; i < BARS; i++) { d->bar[i] = Rf(&d->rng); d->barT[i] = Rf(&d->rng); d->barPk[i] = d->bar[i]; }
    for (i = 0; i < PROGS; i++) { NewProg(d, i); d->pVal[i] = Rf(&d->rng) * 0.9; }
    for (i = 0; i < CELLS; i++) d->cell[i] = (unsigned char)(Ri(&d->rng, 100) < 50 ? 0 : 1 + Ri(&d->rng, 3));
    GenTicker(d, d->tkA, sizeof d->tkA);
    GenTicker(d, d->tkB, sizeof d->tkB);
    d->cSeed = Rnd(&d->rng);
    CityRoute(d);
    d->cvx = d->rt[0][0]; d->cvy = d->rt[0][1];
    d->brSubj = Ri(&d->rng, 9000) + 1000;
    InitCode(d);
    InitCloud(d);
    InitDna(d);
    d->dnaMatch = 90;
    d->hr = d->hrT = 72; d->spo2 = 98; d->temp = 37.0; d->bpS = 118; d->bpD = 76;
    NewPrint(d);
    for (i = 0; i < TROWS; i++) NewRow(d, i);
    for (i = 0; i < 3; i++) { int k; for (k = 0; k < CHN; k++) d->ch[i][k] = (float)(0.5 + 0.1 * i); }
    for (i = 0; i < NDIAL; i++) d->dv[i] = d->dtg[i] = 0.3 + Rf(&d->rng) * 0.4;
    for (i = 0; i < NSLD; i++) d->sv[i] = d->stg[i] = Rf(&d->rng);
    for (i = 0; i < 5; i++) { d->spPk[i] = Rf(&d->rng); d->spPv[i] = (Rf(&d->rng) - 0.5) * 0.1; }
    d->rgA2 = PI;
    d->rgE = 6.8;
    InitNet(d);
    NewTrace(d);
    NewFloor(d);
    InitOrbit(d);
    InitStorm(d);
    InitMolecule(d);
    NewCode(d);
    InitSonar(d);
    d->dmNext = 1;
    d->smNext = 3 + Rf(&d->rng) * 5;
    for (i = 0; i < NMOD; i++) d->prevX[i] = -1e9;
    for (i = 0; i < MAXSLOT; i++) d->slot[i].mod = -1;
    /* pre-run so buffers and graphs start full */
    for (i = 0; i < 150; i++) {
        UpdateEcg(d, 1 / 30.0); UpdateSpectro(d, 1 / 30.0); UpdateChart(d, 1 / 3.0); UpdateSeismo(d, 1 / 12.0);
    }
}

static void DashStart(Dash *d)
{
    BuildLayout(d);
    StartOpening(d);
    d->hdrOpen = d->tkOpen = 0;
}

/* ---------------------------------------------------------------- update */
static void DashUpdate(Dash *d, double dt)
{
    double sdt = dt * g_speed;
    int i;
    if (!d->active) return;
    d->t += sdt;
    UpdateLog(d, sdt);
    UpdateHex(d, sdt);
    UpdateGlobe(d, sdt);
    UpdateRadar(d, sdt);
    UpdateBars(d, sdt);
    UpdateProg(d, sdt);
    UpdateMatrix(d, sdt);
    UpdateCity(d, sdt);
    UpdateCode(d, sdt);
    UpdateCloud(d, sdt);
    UpdateEcg(d, sdt);
    UpdatePrint(d, sdt);
    UpdateTable(d, sdt);
    UpdateSpectro(d, sdt);
    UpdateRing(d, sdt);
    UpdateNet(d, sdt);
    UpdateDials(d, sdt);
    UpdateSliders(d, sdt);
    UpdateChart(d, sdt);
    UpdateTrace(d, sdt);
    UpdateThermal(d, sdt);
    UpdateOrbit(d, sdt);
    UpdateStorm(d, sdt);
    UpdateMolecule(d, sdt);
    UpdateCrack(d, sdt);
    UpdateSonar(d, sdt);
    UpdateDamage(d, sdt);
    UpdateSeismo(d, sdt);
    d->wPh[0] += sdt * 2.1; d->wPh[1] += sdt * 3.7; d->wPh[2] += sdt * 0.7; d->wPh[3] += sdt * 1.3;
    d->dnaPh += sdt * 0.9;
    d->dnaScroll += sdt * 2.2;
    d->dnaMatch += ((88 + Rf(&d->rng) * 11) - d->dnaMatch) * sdt * 0.5;
    d->tkX += sdt * 70.0 * ((d->rc.bottom - d->rc.top) / 1080.0 + 0.3);

    /* layout state machine */
    d->phaseT += sdt;
    for (i = 0; i < d->ns; i++) d->slot[i].age += sdt;
    switch (d->phase) {
    case 0: /* showing */
        d->life -= sdt;
        if (d->life <= 0) {
            d->phase = 1; d->phaseT = 0;
            for (i = 0; i < d->ns; i++) d->slot[i].delay = Rf(&d->rng) * 0.4;
        }
        break;
    case 1: /* closing */
        for (i = 0; i < d->ns; i++) d->slot[i].open = 1 - Smooth((d->phaseT - d->slot[i].delay) / 0.45);
        d->hdrOpen = d->tkOpen = 1 - Smooth(d->phaseT / 0.5);
        if (d->phaseT > 0.95) { d->phase = 2; d->phaseT = 0; for (i = 0; i < d->ns; i++) d->slot[i].open = 0; }
        break;
    case 2: /* gap */
        if (d->phaseT > RECONF_SECONDS) { BuildLayout(d); StartOpening(d); }
        break;
    case 3: /* opening */
        for (i = 0; i < d->ns; i++) {
            d->slot[i].open = Smooth((d->phaseT - d->slot[i].delay) / 0.55);
            if (d->slot[i].open < 1) d->slot[i].age = 0;
        }
        d->hdrOpen = d->tkOpen = Smooth(d->phaseT / 0.5);
        if (d->phaseT > 1.1) {
            d->phase = 0; d->phaseT = 0;
            for (i = 0; i < d->ns; i++) d->slot[i].open = 1;
            d->hdrOpen = d->tkOpen = 1;
            d->life = d->mini ? 7 : 24 + Rf(&d->rng) * 16;
        }
        break;
    }
}

/* ---------------------------------------------------------------- render */
#ifndef QRETRO /* QTerm (qterm/qchrome.h) supplies its own terminal-style Collapsed, Panel, DrawHeader, DrawTicker */
static void Collapsed(HDC h, Dash *d, RECT r, double e, const char *msg)
{
    double ew = Smooth(e / 0.45), eh = Smooth((e - 0.35) / 0.65);
    int w = r.right - r.left, hh = r.bottom - r.top, cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    int cw = IMAX(6, (int)(w * ew)), chh = IMAX(2, (int)(hh * eh));
    if (e <= 0.001) return;
    Box(h, cx - cw / 2, cy - chh / 2, cx + cw / 2, cy + chh / 2, bPanel);
    Frame(h, cx - cw / 2, cy - chh / 2, cx + cw / 2, cy + chh / 2, pMid);
    SelectObject(h, pRamp[15]);
    Line(h, cx - cw / 2, cy, cx + cw / 2, cy);
    if (msg && chh > d->lhS * 3 && cw > d->cwS * ((int)strlen(msg) + 4)) {
        SelectObject(h, d->fS);
        TC(h, cx, cy - d->lhS - 4, fmod(d->t, 0.4) < 0.25 ? TH.hi : TH.dim, msg);
    }
}

static RECT Panel(HDC h, Dash *d, RECT rr, const char *title, const char *tag)
{
    RECT in;
    int x = rr.left, y = rr.top, w = rr.right - rr.left, hh = rr.bottom - rr.top;
    int c = IMIN(w, hh) / 8, th = d->lhS + 4;
    if (c > 22) c = 22;
    if (c < 4) c = 4;
    Box(h, x, y, x + w, y + hh, bPanel);
    Box(h, x + 1, y + 1, x + w - 1, y + 1 + th, bGrid);
    Frame(h, x, y, x + w, y + hh, pDim);
    SelectObject(h, pHi2);
    Line(h, x, y + c, x, y); LineTo(h, x + c, y);
    Line(h, x + w - 1 - c, y, x + w - 1, y); LineTo(h, x + w - 1, y + c);
    Line(h, x + w - 1, y + hh - 1 - c, x + w - 1, y + hh - 1); LineTo(h, x + w - 1 - c, y + hh - 1);
    Line(h, x + c, y + hh - 1, x, y + hh - 1); LineTo(h, x, y + hh - 1 - c);
    SelectObject(h, d->fS);
    Box(h, x + 6, y + 6, x + 6 + IMAX(3, d->lhS / 3), y + th - 3, bHi);
    T(h, x + 10 + IMAX(3, d->lhS / 3), y + 3, TH.hi, "%s", title);
    if (tag && w > d->cwS * ((int)strlen(title) + (int)strlen(tag) + 6)) TR(h, x + w - 8, y + 3, TH.dim, tag);
    in.left = x + 5; in.top = y + th + 5; in.right = x + w - 5; in.bottom = y + hh - 5;
    return in;
}
#endif

static void ModTag(Dash *d, int m, char *b, int n)
{
    switch (m) {
    case M_GLOBE: _snprintf(b, n, "FEED %s", d->gs == 2 ? "LOCK" : "SCAN"); break;
    case M_CITY: _snprintf(b, n, "CAM NET %02d", d->unitId); break;
    case M_RADAR: _snprintf(b, n, "SWEEP %03d", (int)d->sweep); break;
    case M_LOG: _snprintf(b, n, "PID %05d", 1000 + (d->hdrNode * 337) % 9000); break;
    case M_HEX: _snprintf(b, n, "0x%04X", d->hexAddr); break;
    case M_BARS: _snprintf(b, n, "GB/S"); break;
    case M_ASM: case M_JS: case M_COBOL: case M_FORTRAN: case M_LISP: case M_PASCAL: case M_DIFF: CodeTag(d, m, b, n); break;
    case M_ECG: _snprintf(b, n, "BED %02d", 1 + d->brSubj % 12); break;
    case M_PRINT: _snprintf(b, n, "AFIS-%d", 2 + d->hdrNode % 7); break;
    case M_TABLE: _snprintf(b, n, "%d ROWS", 18000 + d->tbTop * 37); break;
    case M_RING: _snprintf(b, n, "RUN %04d", 2000 + d->hdrNode * 13); break;
    case M_NET: _snprintf(b, n, "SUBNET /%d", 16 + d->hdrNode % 9); break;
    case M_SPECTRO: _snprintf(b, n, "FFT 4096"); break;
    case M_DNA: _snprintf(b, n, "SEQ %c%c%c", d->dnaSeq[3], d->dnaSeq[7], d->dnaSeq[11]); break;
    case M_TRACE: _snprintf(b, n, "LINE %d", 1 + d->hdrNode % 8); break;
    case M_THERMAL: _snprintf(b, n, "IR CAM %02d", 1 + d->hdrNode % 24); break;
    case M_ORBIT: _snprintf(b, n, "%d VEHICLES", 3); break;
    case M_STORM: _snprintf(b, n, "AZ %03d", (int)d->stSweep); break;
    case M_SONAR: _snprintf(b, n, "ARRAY %d", 1 + d->hdrNode % 4); break;
    case M_SEISMO: _snprintf(b, n, "%d SPS", SM_HZ); break;
    default: _snprintf(b, n, "%c%c-%02d", 'A' + (m * 7) % 26, 'A' + (m * 3 + d->hdrNode) % 26, (m * 13 + d->hdrNode) % 100); break;
    }
    b[n - 1] = 0;
}

static void DrawMod(HDC h, Dash *d, int m, RECT in)
{
    switch (m) {
    case M_GLOBE: DrawGlobe(h, d, in); break;
    case M_CITY: DrawCity(h, d, in); break;
    case M_RADAR: DrawRadar(h, d, in); break;
    case M_LOG: DrawLog(h, d, in); break;
    case M_MATRIX: DrawMatrix(h, d, in); break;
    case M_PROG: DrawProgress(h, d, in); break;
    case M_BARS: DrawBars(h, d, in); break;
    case M_ASM: DrawAsm(h, d, in); break;
    case M_JS: DrawJs(h, d, in); break;
    case M_COBOL: DrawCobol(h, d, in); break;
    case M_FORTRAN: DrawFortran(h, d, in); break;
    case M_LISP: DrawLisp(h, d, in); break;
    case M_PASCAL: DrawPascal(h, d, in); break;
    case M_DIFF: DrawDiff(h, d, in); break;
    case M_CLOUD: DrawCloud(h, d, in); break;
    case M_DNA: DrawDna(h, d, in); break;
    case M_ECG: DrawEcg(h, d, in); break;
    case M_PRINT: DrawPrint(h, d, in); break;
    case M_TABLE: DrawTable(h, d, in); break;
    case M_SPECTRO: DrawSpectro(h, d, in); break;
    case M_RING: DrawRing(h, d, in); break;
    case M_NET: DrawNet(h, d, in); break;
    case M_DIALS: DrawDials(h, d, in); break;
    case M_SLIDERS: DrawSliders(h, d, in); break;
    case M_CHART: DrawChart(h, d, in); break;
    case M_WAVE: DrawWave(h, d, in); break;
    case M_HEX: DrawHex(h, d, in); break;
    case M_TRACE: DrawTrace(h, d, in); break;
    case M_THERMAL: DrawThermal(h, d, in); break;
    case M_ORBIT: DrawOrbit(h, d, in); break;
    case M_STORM: DrawStorm(h, d, in); break;
    case M_MOLECULE: DrawMolecule(h, d, in); break;
    case M_CRACK: DrawCrack(h, d, in); break;
    case M_SONAR: DrawSonar(h, d, in); break;
    case M_DAMAGE: DrawDamage(h, d, in); break;
    case M_SEISMO: DrawSeismo(h, d, in); break;
    }
}

static void DrawSlot(HDC h, Dash *d, Slot *s, int dx, int dy)
{
    RECT r = s->r, in;
    char tag[40];
    OffsetRect(&r, dx, dy);
    if (s->open < 0.999) { Collapsed(h, d, r, s->open, d->phase == 3 ? "ESTABLISHING LINK" : "LINK CLOSED"); return; }
    if (s->mod < 0) {
        in = Panel(h, d, r, "AUXILIARY FEED", NULL);
        SelectObject(h, d->fS);
        TC(h, (in.left + in.right) / 2, (in.top + in.bottom) / 2 - d->lhS / 2, fmod(d->t, 1.2) < 0.7 ? TH.dim : TH.grid, "AWAITING SIGNAL");
        return;
    }
    ModTag(d, s->mod, tag, sizeof tag);
    in = Panel(h, d, r, MI[s->mod].title[s->title], tag);
    if (s->age < 0.5) {
        int sd = SaveDC(h), y = in.top + (int)((in.bottom - in.top) * Smooth(s->age / 0.5));
        IntersectClipRect(h, in.left, in.top, in.right, y);
        DrawMod(h, d, s->mod, in);
        RestoreDC(h, sd);
        SelectObject(h, pRamp[15]); Line(h, in.left, y, in.right, y);
        SelectObject(h, pRamp[6]); Line(h, in.left, y + 2, in.right, y + 2);
    } else {
        int sd = SaveDC(h);
        IntersectClipRect(h, r.left + 1, r.top + 1, r.right - 1, r.bottom - 1);
        DrawMod(h, d, s->mod, in);
        RestoreDC(h, sd);
    }
}

#ifndef QRETRO
static void DrawHeader(HDC h, Dash *d, int x, int y, int w, int hh, int m)
{
    SYSTEMTIME st;
    char b[96];
    int tw, ctw, big = 1, blink = fmod(d->t, 1.0) < 0.6, stn = d->hdrStation;
    static const char *sub[3] = { "// SECTOR 7-G  // NODE %s-%02d  // CLEARANCE LEVEL 5",
                                  "// LAB 4  // SPECIMEN ARCHIVE %s-%02d  // CONTAINMENT NOMINAL",
                                  "// CORE %s-%02d  // FIELD STABILITY 99.97%%  // TIER 3 ACCESS" };
    Box(h, x, y, x + w, y + hh, bGrid);
    SelectObject(h, pMid);
    if (d->hdrPos == 0) Line(h, x, y + hh - 1, x + w, y + hh - 1); else Line(h, x, y, x + w, y);
    GetSystemTime(&st);
    _snprintf(b, sizeof b, "%04d.%02d.%02d  %02d:%02d:%02d.%d Z", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds / 100);
    b[95] = 0;
    SelectObject(h, d->fM);
    ctw = TW(h, b);
    SelectObject(h, d->fL);
    tw = TW(h, STATION_TITLE[stn]);
    if (tw + ctw + m * 3 + d->cwS * 12 > w) { SelectObject(h, d->fM); tw = TW(h, STATION_TITLE[stn]); big = 0; }
    T(h, x + m, y + (hh - (big ? d->lhL : d->lhM)) / 2, TH.hi, "%s", STATION_TITLE[stn]);
    SelectObject(h, d->fS);
    if (w > tw + ctw + d->cwS * 90) T(h, x + m * 2 + tw, y + (hh - d->lhS) / 2, TH.mid, sub[stn], CODES[d->hdrCode], d->hdrNode);
    SelectObject(h, d->fM);
    if (tw + ctw + m * 3 < w) TR(h, x + w - m, y + (hh - d->lhM) / 2, TH.white, b);
    tw = ctw;
    SelectObject(h, d->fS);
    if (w > TW(h, STATION_TITLE[stn]) + ctw + d->cwS * 24) {
        int lx = x + w - m - tw - m - d->cwS * 10, ly = y + (hh - d->lhS) / 2;
        if (blink) Circle(h, lx + d->lhS / 4, ly + d->lhS / 2, d->lhS / 4, NULL, bAlert);
        T(h, lx + d->lhS / 2 + 6, ly, blink ? TH.alert : TH.dim, "LIVE");
    }
}

static void DrawTicker(HDC h, Dash *d, int x, int y, int w, int hh, int m)
{
    int sd, wa;
    Box(h, x, y, x + w, y + hh, bGrid);
    SelectObject(h, pDim);
    if (d->hdrPos == 0) Line(h, x, y, x + w, y); else Line(h, x, y + hh - 1, x + w, y + hh - 1);
    SelectObject(h, d->fS);
    wa = TW(h, d->tkA);
    if (wa > 0 && d->tkX >= wa) {
        d->tkX -= wa;
        memcpy(d->tkA, d->tkB, sizeof d->tkA);
        GenTicker(d, d->tkB, sizeof d->tkB);
        wa = TW(h, d->tkA);
    }
    sd = SaveDC(h);
    IntersectClipRect(h, x + m, y, x + w - m, y + hh);
    SetTextColor(h, TH.mid);
    TextOutA(h, x + m - (int)d->tkX, y + (hh - d->lhS) / 2, d->tkA, (int)strlen(d->tkA));
    TextOutA(h, x + m - (int)d->tkX + wa, y + (hh - d->lhS) / 2, d->tkB, (int)strlen(d->tkB));
    RestoreDC(h, sd);
}
#endif

static void DashRender(HDC h, Dash *d)
{
    RECT rc = d->rc;
    int x0 = rc.left, y0 = rc.top, W = rc.right - rc.left, H = rc.bottom - rc.top, i;
    int m = Margin(d), dx = 0, dy = 0;
    FillRect(h, &rc, bBg);
    if (!d->active) return;
    SetBkMode(h, TRANSPARENT);
#ifndef QRETRO
    if (!d->mini) {
        int sp = IMAX(16, H / 24);
        dx = (int)(sin(d->t * 0.037 + d->monIdx) * m * 0.5);
        dy = (int)(cos(d->t * 0.029 + d->monIdx * 2) * m * 0.5);
        SelectObject(h, pFaint);
        for (i = sp + dx % sp; i < W; i += sp) Line(h, x0 + i, y0, x0 + i, y0 + H);
        for (i = sp + dy % sp; i < H; i += sp) Line(h, x0, y0 + i, x0 + W, y0 + i);
    }
#else
    if (!d->mini) {
        dx = (int)(sin(d->t * 0.037 + d->monIdx) * m * 0.5);
        dy = (int)(cos(d->t * 0.029 + d->monIdx * 2) * m * 0.5);
    }
#endif
    for (i = 0; i < d->ns; i++) DrawSlot(h, d, &d->slot[i], dx, dy);
    if (!d->mini) {
        int hh = HeaderH(d), ft = TickerH(d);
        RECT hr, tr;
        SetRect(&hr, x0 + dx, d->hdrPos == 0 ? y0 : y0 + H - hh, x0 + W + dx, d->hdrPos == 0 ? y0 + hh : y0 + H);
        SetRect(&tr, x0 + dx, d->hdrPos == 0 ? y0 + H - ft : y0, x0 + W + dx, d->hdrPos == 0 ? y0 + H : y0 + ft);
        if (d->hdrOpen >= 0.999) DrawHeader(h, d, hr.left, hr.top, W, hh, m * 2);
        else Collapsed(h, d, hr, d->hdrOpen, NULL);
        if (d->tkPos) {
            if (d->tkOpen >= 0.999) DrawTicker(h, d, tr.left, tr.top, W, ft, m * 2);
            else Collapsed(h, d, tr, d->tkOpen, NULL);
        }
    }
#ifdef QRETRO
    if (d->phase == 2) RetroReconf(h, d);
#else
    if (d->phase == 2) {
        int cx = x0 + W / 2, cy = y0 + H / 2, k, n = (int)(d->phaseT / 0.7 * 24);
        SelectObject(h, d->mini ? d->fS : d->fM);
        TC(h, cx, cy - (d->mini ? d->lhS : d->lhM) - 6, TH.hi, d->mini ? "RECONFIGURING" : "RECONFIGURING DISPLAY MATRIX");
        for (k = 0; k < 24; k++) {
            int bw = d->mini ? 3 : d->cwS;
            Box(h, cx - 12 * (bw + 2) + k * (bw + 2), cy + 2, cx - 12 * (bw + 2) + k * (bw + 2) + bw, cy + 2 + IMAX(3, d->lhS / 2), k < n ? bHi : bGrid);
        }
    }
#endif
}
