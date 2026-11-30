/* QTerm layout engine: tiled windows, terminal-style erase/redraw transitions, status bar, rendering */

typedef struct { int n; signed char r[7][4]; } Tmpl;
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
    { 4, { {0,0,6,8},{6,0,6,3},{6,3,6,3},{6,6,6,2} } },
};
#define NTL ((int)(sizeof TL / sizeof *TL))
static const Tmpl TP[] = {
    { 4, { {0,0,8,6},{0,6,4,3},{4,6,4,3},{0,9,8,3} } },
    { 4, { {0,0,8,3},{0,3,8,6},{0,9,4,3},{4,9,4,3} } },
    { 4, { {0,0,4,4},{4,0,4,4},{0,4,8,5},{0,9,8,3} } },
    { 3, { {0,0,8,4},{0,4,8,4},{0,8,8,4} } },
};
#define NTP ((int)(sizeof TP / sizeof *TP))
static const int QFILL[] = { Q_SHELL, Q_OCTAL, Q_TOP, Q_TELEX, Q_PROJ, Q_INTERCEPT };
static const int QHERO[] = { Q_GLOBE, Q_GADGET, Q_MAP, Q_RADAR, Q_DOSSIER, Q_SCOPE, Q_CLOCK, Q_SAT };

static int QFits(Q *q, int m, int w, int h, int loose)
{
    double a = (double)(w * q->cw) / IMAX(1, h * q->ch);
    if (loose == 2) return w >= QI[m].minW / 2 && h >= QI[m].minH / 2;
    if (loose) return w >= QI[m].minW * 3 / 4 && h >= QI[m].minH * 3 / 4;
    return w >= QI[m].minW && h >= QI[m].minH && a >= QI[m].amin && a <= QI[m].amax;
}

static void QSetPool(Q *q, int monIdx, int nMon)
{
    int m;
    q->npool = 0;
    q->monIdx = monIdx;
    for (m = 0; m < NQM; m++) {
        int st = m / 6, inc;
        if (nMon <= 1) inc = 1;
        else if (nMon == 2) inc = st == monIdx || (st == 2 && (m % 2) == monIdx);
        else inc = st == monIdx % 3;
        if (inc) q->pool[q->npool++] = m;
    }
    q->station = nMon <= 1 ? -1 : (nMon == 2 ? monIdx : monIdx % 3);
}

static void HercSetup(Q *q, Win *w)
{
    int ix = w->x + 1, iy = w->y + 1, iw = w->w - 2, ih = w->h - 2;
    free(w->hb);
    w->hb = NULL;
    w->hw = 0;
    if (w->mod < 0 || !QI[w->mod].herc) return;
    w->hx = ix; w->hy = iy; w->hw = iw; w->hh = ih;
    if (q->mini) { /* preview box: graphics only */ }
    else if (w->mod == Q_GADGET) {
        if (iw * q->cw > ih * q->ch * 1.7) w->hw = iw * 58 / 100;
        else w->hh = ih - 7;
    } else if (w->mod == Q_SCOPE) w->hh = ih - 3;
    else if (w->mod == Q_GLOBE) w->hh = ih - 2;
    if (w->hw < 4 || w->hh < 3) { w->hw = 0; return; }
    w->hsx = IMAX(2, q->cw / 4);
    w->hsy = IMAX(2, w->hsx * 3 / 2);
    w->hbw = w->hw * q->cw / w->hsx;
    w->hbh = w->hh * q->ch / w->hsy;
    w->hb = (unsigned char *)calloc((size_t)w->hbw * w->hbh, 1);
    if (!w->hb) w->hw = 0;
}

static void QAssign(Q *q)
{
    int used[NQM], order[MAXWIN], i, j, k, pass;
    long total = 0;
    memset(used, 0, sizeof used);
    for (i = 0; i < q->nw; i++) { order[i] = i; total += (long)q->win[i].w * q->win[i].h; }
    for (i = 0; i < q->nw; i++)
        for (j = i + 1; j < q->nw; j++)
            if ((long)q->win[order[j]].w * q->win[order[j]].h > (long)q->win[order[i]].w * q->win[order[i]].h) { k = order[i]; order[i] = order[j]; order[j] = k; }
    for (i = 0; i < q->nw; i++) {
        Win *w = &q->win[order[i]];
        int best = -1, hero = (long)w->w * w->h >= total * 0.2;
        double bs = -1e9, cx = w->x + w->w / 2.0, cy = w->y + w->h / 2.0;
        for (pass = 0; pass < 4 && best < 0; pass++) {
            int nc = pass == 3 ? (int)(sizeof QFILL / sizeof *QFILL) : q->npool;
            for (k = 0; k < nc; k++) {
                int m = pass == 3 ? QFILL[k] : q->pool[k];
                double sc;
                if (used[m] || !QFits(q, m, w->w, w->h, pass == 0 ? 0 : pass == 2 ? 2 : 1)) continue;
                sc = Rf(&q->rng);
                if (hero) sc += QI[m].hero ? 2.5 : 0; else sc -= QI[m].hero ? 1.2 : 0;
                if (q->prevX[m] > -1e8 && fabs(cx - q->prevX[m]) < q->cols * 0.18 && fabs(cy - q->prevY[m]) < q->rows * 0.2) sc -= 3;
                if (sc > bs) { bs = sc; best = m; }
            }
        }
        w->mod = best;
        w->title = Ri(&q->rng, 3);
        w->dbl = i == 0;
        w->age = 0;
        if (best >= 0) used[best] = 1;
        HercSetup(q, w);
    }
    for (k = 0; k < NQM; k++) q->prevX[k] = -1e9;
    for (i = 0; i < q->nw; i++)
        if (q->win[i].mod >= 0) { q->prevX[q->win[i].mod] = q->win[i].x + q->win[i].w / 2.0; q->prevY[q->win[i].mod] = q->win[i].y + q->win[i].h / 2.0; }
    q->hdrStation = (q->nw && q->win[order[0]].mod >= 0) ? q->win[order[0]].mod / 6 : (q->station < 0 ? 0 : q->station);
}

static void QBuild(Q *q)
{
    int i, top, bot, GX, GY, nt, tries;
    const Tmpl *tp;
    q->layouts++;
    if (q->mini) {
        int best = q->win[0].mod, k;
        for (k = 0; k < 10 && best == q->win[0].mod; k++) best = QHERO[Ri(&q->rng, (int)(sizeof QHERO / sizeof *QHERO))];
        q->nw = 1;
        q->win[0].x = 0; q->win[0].y = 0; q->win[0].w = q->cols; q->win[0].h = q->rows;
        q->win[0].mod = best; q->win[0].title = Ri(&q->rng, 3); q->win[0].dbl = 1; q->win[0].age = 0;
        HercSetup(q, &q->win[0]);
        q->barPos = -1;
        return;
    }
    if ((q->rows * q->ch) > (q->cols * q->cw) * 1.05) { tp = TP; nt = NTP; GX = 8; GY = 12; }
    else { tp = TL; nt = NTL; GX = 12; GY = 8; }
    for (tries = 0; tries < 20; tries++) {
        i = Ri(&q->rng, nt);
        if (i != q->tmpl && tp[i].n <= q->npool) break;
    }
    q->tmpl = i;
    tp = &tp[i];
    q->barPos = Ri(&q->rng, 2);
    top = q->barPos == 0 ? 1 : 0;
    bot = q->barPos == 0 ? q->rows : q->rows - 1;
    {
        int flip = Ri(&q->rng, 2);
        q->nw = tp->n;
        for (i = 0; i < tp->n; i++) {
            int gx = tp->r[i][0], gy = tp->r[i][1], gw = tp->r[i][2], gh = tp->r[i][3];
            int x0, x1, y0, y1;
            Win *w = &q->win[i];
            if (flip) gx = GX - gx - gw;
            x0 = gx * q->cols / GX; x1 = (gx + gw) * q->cols / GX;
            y0 = top + gy * (bot - top) / GY; y1 = top + (gy + gh) * (bot - top) / GY;
            w->x = x0; w->w = x1 - x0 - (gx + gw < GX ? 1 : 0);
            w->y = y0; w->h = y1 - y0;
        }
    }
    QAssign(q);
}

/* ------------------------------------------------------------------ init */
static void QInit(Q *q, RECT rc, int mini, unsigned seed, int amber, HDC ref)
{
    int W = rc.right - rc.left, H = rc.bottom - rc.top, i, B, fh;
    TEXTMETRICA tm;
    HGDIOBJ o;
    memset(q, 0, sizeof *q);
    q->rc = rc;
    q->mini = mini;
    q->active = 1;
    q->station = -1;
    q->tmpl = -1;
    q->rng = Hash3((int)seed, (int)(seed >> 11) + 7, 0x9E3779B9u) | 1;
    for (i = 0; i < 8; i++) Rnd(&q->rng);
    SetPhosphor(q, amber);
    B = (int)(sqrt((double)W * H) * 0.75);
    if (B > H) B = H;
    fh = mini ? IMAX(7, H / 16) : IMAX(12, B / 44);
    q->font = CreateFontA(-fh, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Lucida Console");
    o = SelectObject(ref, q->font);
    GetTextMetricsA(ref, &tm);
    SelectObject(ref, o);
    q->cw = tm.tmAveCharWidth > 0 ? tm.tmAveCharWidth : 8;
    q->ch = tm.tmHeight > 0 ? tm.tmHeight : 14;
    /* leave a margin so the slow drift never pushes text off the screen */
    q->cols = IMIN(MAXCOLS, mini ? W / q->cw : (W - q->cw * 2) / q->cw);
    q->rows = IMIN(MAXROWS, mini ? H / q->ch : (int)((H - q->ch * 0.9) / q->ch));
    q->ox = rc.left + (W - q->cols * q->cw) / 2;
    q->oy = rc.top + (H - q->rows * q->ch) / 2;
    {
        static const char *hosts[4] = { "qmaster", "qlab", "qvault", "qnode4" };
        _snprintf(q->host, sizeof q->host, "%s", mini ? "qm" : hosts[Ri(&q->rng, 4)]);
    }
    q->host[sizeof q->host - 1] = 0;
    /* module init */
    q->mapTo = -1; MapRoute(q);
    for (i = 0; i < 8; i++) { q->rdA[i] = Rf(&q->rng) * 360; q->rdR[i] = 0.2 + Rf(&q->rng) * 0.75; q->rdId[i] = Ri(&q->rng, 99); }
    q->acUser = Ri(&q->rng, NBIRDS);
    strcpy(q->acGuess, "AARDVARK1");
    q->ckLeft = 200 + Rf(&q->rng) * 300; q->ckOp = Ri(&q->rng, 8);
    q->gdModel = Ri(&q->rng, 4);
    q->scMatch = 90;
    q->tmSpeed = 120; q->tmFuel = 0.8; q->tmTemp = 90; q->tmBoost = 0.5;
    for (i = 0; i < 128; i++) q->tmHist[i] = 120 + 40 * sin(i * 0.1);
    for (i = 0; i < 512; i++) q->ocB[i] = (unsigned char)Ri(&q->rng, 256);
    q->ocAddr = Rnd(&q->rng) & 0x7FFF0;
    for (i = 0; i < 10; i++) { NewProj(q, i); q->pjVal[i] = Rf(&q->rng) * 0.9; }
    NewDossier(q);
    q->dsT = 20;
    NewCipher(q);
    q->cpT = Rf(&q->rng) * 6;
    for (i = 0; i < 16; i++) { q->tpCpu[i] = Rf(&q->rng) * 0.5; q->tpPid[i] = 100 + Ri(&q->rng, 30000); q->tpTime[i] = Rf(&q->rng) * 9000; q->tpOrder[i] = i; }
    q->tpLoad[0] = 0.4; q->tpLoad[1] = 0.5; q->tpLoad[2] = 0.45;
    for (i = 0; i < NQM; i++) q->prevX[i] = -1e9;
    for (i = 0; i < MAXWIN; i++) q->win[i].mod = -1;
    /* pre-run so terminals and graphs start populated */
    for (i = 0; i < 300; i++) {
        double d = 1 / 15.0;
        q->sh.fast = 1;
        UpdateShell(q, d * 3); UpdateTelex(q, d * 3); UpdateIntercept(q, d * 3); UpdateScope(q, d); UpdateTelem(q, d); UpdateTop(q, d);
    }
}

static void QStart(Q *q)
{
    QBuild(q);
    q->phase = 3;
    q->phaseT = 0;
}

/* ---------------------------------------------------------------- update */
static void QUpdate(Q *q, double dt)
{
    double sdt = dt * g_speed;
    int i;
    if (!q->active) return;
    q->t += sdt;
    q->dt = sdt;
    UpdateShell(q, sdt); UpdateMap(q, sdt); UpdateTelex(q, sdt); UpdateRadar(q, sdt); UpdateAccess(q, sdt); UpdateClock(q, sdt);
    UpdateGadget(q, sdt); UpdateScope(q, sdt); UpdateTelem(q, sdt); UpdateFreq(q, sdt); UpdateOctal(q, sdt); UpdateProj(q, sdt);
    UpdateDossier(q, sdt); UpdateCipher(q, sdt); UpdateGlobe(q, sdt); UpdateSat(q, sdt); UpdateTop(q, sdt); UpdateIntercept(q, sdt);
    for (i = 0; i < q->nw; i++) q->win[i].age += sdt;
    q->phaseT += sdt;
    switch (q->phase) {
    case 0:
        q->life -= sdt;
        if (q->life <= 0) { q->phase = 1; q->phaseT = 0; }
        break;
    case 1:
        if (q->phaseT > 0.55) { q->phase = 2; q->phaseT = 0; }
        break;
    case 2:
        if (q->phaseT > (q->mini ? 0.5 : 1.3)) { QBuild(q); q->phase = 3; q->phaseT = 0; }
        break;
    case 3:
        if (q->phaseT > 1.0) { q->phase = 0; q->phaseT = 0; q->life = q->mini ? 8 : 24 + Rf(&q->rng) * 16; }
        break;
    }
}

/* ---------------------------------------------------------------- render */
static void QDrawFrame(Q *q, Win *w)
{
    int i, dbl = w->dbl;
    WCHAR h = dbl ? D_H : C_H, v = dbl ? D_V : C_V;
    char t[80];
    Put(q, w->x, w->y, dbl ? D_TL : C_TL, A_NORM);
    Put(q, w->x + w->w - 1, w->y, dbl ? D_TR : C_TR, A_NORM);
    Put(q, w->x, w->y + w->h - 1, dbl ? D_BL : C_BL, A_NORM);
    Put(q, w->x + w->w - 1, w->y + w->h - 1, dbl ? D_BR : C_BR, A_NORM);
    for (i = 1; i < w->w - 1; i++) { Put(q, w->x + i, w->y, h, A_NORM); Put(q, w->x + i, w->y + w->h - 1, h, A_NORM); }
    for (i = 1; i < w->h - 1; i++) { Put(q, w->x, w->y + i, v, A_NORM); Put(q, w->x + w->w - 1, w->y + i, v, A_NORM); }
    _snprintf(t, sizeof t, " %s ", w->mod >= 0 ? QI[w->mod].title[w->title] : "standby");
    t[79] = 0;
    PutS(q, w->x + 2, w->y, dbl ? A_REV : A_BRIGHT, t);
    if (w->w > (int)strlen(t) + 16) {
        _snprintf(t, sizeof t, "[ttyp%d]", (w->mod * 3 + q->monIdx) % 10);
        PutS(q, w->x + w->w - 10, w->y, A_DIM, t);
    }
}

static void QDrawMod(Q *q, Win *w, int x, int y, int ww, int hh)
{
    switch (w->mod) {
    case Q_SHELL: DrawShell(q, w, x, y, ww, hh); break;
    case Q_MAP: DrawMap(q, w, x, y, ww, hh); break;
    case Q_TELEX: DrawTelex(q, w, x, y, ww, hh); break;
    case Q_RADAR: DrawRadar(q, w, x, y, ww, hh); break;
    case Q_ACCESS: DrawAccess(q, w, x, y, ww, hh); break;
    case Q_CLOCK: DrawClock(q, w, x, y, ww, hh); break;
    case Q_GADGET: DrawGadget(q, w, x, y, ww, hh); break;
    case Q_SCOPE: DrawScope(q, w, x, y, ww, hh); break;
    case Q_TELEM: DrawTelem(q, w, x, y, ww, hh); break;
    case Q_FREQ: DrawFreq(q, w, x, y, ww, hh); break;
    case Q_OCTAL: DrawOctal(q, w, x, y, ww, hh); break;
    case Q_PROJ: DrawProj(q, w, x, y, ww, hh); break;
    case Q_DOSSIER: DrawDossier(q, w, x, y, ww, hh); break;
    case Q_CIPHER: DrawCipher(q, w, x, y, ww, hh); break;
    case Q_GLOBE: DrawGlobe(q, w, x, y, ww, hh); break;
    case Q_SAT: DrawSat(q, w, x, y, ww, hh); break;
    case Q_TOP: DrawTop(q, w, x, y, ww, hh); break;
    case Q_INTERCEPT: DrawIntercept(q, w, x, y, ww, hh); break;
    }
}

static void QCompose(Q *q)
{
    int r, c, i;
    for (r = 0; r < q->rows; r++) for (c = 0; c < q->cols; c++) { q->cell[r][c].ch = ' '; q->cell[r][c].at = A_NORM; }
    SetClip(q, 0, 0, q->cols, q->rows);
    if (q->phase == 2) {
        char b[120];
        int n = (int)(q->phaseT * 40);
        _snprintf(b, sizeof b, "q@%s%% qmon -reconfigure -layout %d", q->host, q->layouts + 1);
        b[119] = 0;
        if (n > (int)strlen(b)) n = (int)strlen(b);
        b[n] = 0;
        PutS(q, 1, 1, A_NORM, b);
        if (q->phaseT > 0.9) PutS(q, 1, 2, A_DIM, "qmon: reallocating display buffers ... done");
        if (fmod(q->t, 0.6) < 0.35) Put(q, 1 + (q->phaseT > 0.9 ? 0 : n), q->phaseT > 0.9 ? 3 : 1, B_FULL, A_NORM);
        return;
    }
    if (q->barPos >= 0) {
        int row = q->barPos == 0 ? 0 : q->rows - 1, x;
        int stn = q->hdrStation;
        char b[200];
        SYSTEMTIME st;
        Fill(q, 0, row, q->cols, ' ', A_REV);
        if (q->cols >= 110) x = 1 + PutF(q, 1, row, A_REV, "QUARTERMASTER SYSTEMS 4.3BSD  %c  %s  %c  %s  %c  LOAD %4.2f", 0xB3, q->host, 0xB3, QSTATION[stn], 0xB3, q->tpLoad[0]);
        else x = 1 + PutF(q, 1, row, A_REV, "QTERM %c %s %c %s", 0xB3, q->host, 0xB3, QSTATION[stn]);
        GetSystemTime(&st);
        _snprintf(b, sizeof b, "%02d:%02d:%02d GMT ", st.wHour, st.wMinute, st.wSecond);
        b[199] = 0;
        if (q->cols - (int)strlen(b) - 1 > x + 1) PutS(q, q->cols - (int)strlen(b) - 1, row, A_REV, b);
        {
            const char *msg = "*** FLASH TRAFFIC WAITING ***";
            int mx = q->cols - (int)strlen(b) - (int)strlen(msg) - 4;
            if (fmod(q->t, 40.0) < 6 && mx > x + 2) PutS(q, mx, row, fmod(q->t, 0.6) < 0.35 ? A_REV : A_NORM, msg);
        }
        /* box-drawing vertical separators inside the bar */
        for (c = 0; c < q->cols; c++) if (q->cell[row][c].ch == 0xB3) q->cell[row][c].ch = C_V;
    }
    for (i = 0; i < q->nw; i++) {
        Win *w = &q->win[i];
        int ix = w->x + 1, iy = w->y + 1, iw = w->w - 2, ih = w->h - 2, rr, cc;
        SetClip(q, 0, 0, q->cols, q->rows);
        QDrawFrame(q, w);
        if (iw < 2 || ih < 1) continue;
        SetClip(q, ix, iy, iw, ih);
        if (w->mod >= 0) QDrawMod(q, w, ix, iy, iw, ih);
        else PutS(q, ix + 1, iy + ih / 2, fmod(q->t, 1.0) < 0.5 ? A_NORM : A_DIM, "NO CARRIER");
        if (w->hb && w->hw)
            for (rr = 0; rr < w->hh; rr++) for (cc = 0; cc < w->hw; cc++) Put(q, w->hx + cc, w->hy + rr, ' ', A_HERC);
    }
    SetClip(q, 0, 0, q->cols, q->rows);
}

static void QRender(HDC h, Q *q)
{
    static WCHAR run[MAXCOLS];
    static int dxs[MAXCOLS];
    static DWORD *tmp = NULL;
    static int tmpN = 0;
    int r, c, i, pass, dx = 0, dy = 0, rmin = 0, rmax;
    int blinkOn = fmod(q->t, 0.9) < 0.55;
    FillRect(h, &q->rc, q->brBg);
    if (!q->active) return;
    QCompose(q);
    rmax = q->rows;
    if (q->phase == 1) rmin = (int)(q->rows * Smooth(q->phaseT / 0.55));
    if (q->phase == 3) rmax = (int)(q->rows * CLAMP01(q->phaseT / 0.9));
    if (!q->mini) { dx = (int)(sin(q->t * 0.031 + q->monIdx) * q->cw * 0.7); dy = (int)(cos(q->t * 0.023 + q->monIdx * 2) * q->ch * 0.35); }
    SetBkMode(h, TRANSPARENT);
    SelectObject(h, q->font);
    for (i = 0; i < MAXCOLS; i++) dxs[i] = q->cw;
    for (pass = 0; pass < 2; pass++) {
        for (r = rmin; r < rmax; r++) {
            int py = q->oy + dy + r * q->ch;
            c = 0;
            while (c < q->cols) {
                int a = q->cell[r][c].at, n = 0, px = q->ox + dx + c * q->cw;
                COLORREF col;
                while (c + n < q->cols && q->cell[r][c + n].at == a) { run[n] = q->cell[r][c + n].ch; n++; }
                c += n;
                if (a == A_HERC) continue;
                if (a == A_BLINK && !blinkOn) continue;
                if (a == A_REV || a == A_REVDIM) {
                    if (pass == 0) {
                        RECT rr;
                        SetRect(&rr, px, py, px + n * q->cw, py + q->ch);
                        FillRect(h, &rr, a == A_REV ? q->brNorm : q->brDim);
                        continue;
                    }
                    col = q->cBg;
                } else {
                    int k, blank = 1;
                    for (k = 0; k < n; k++) if (run[k] != ' ') { blank = 0; break; }
                    if (blank) continue;
                    col = a == A_BRIGHT || a == A_BLINK ? q->cBright : a == A_DIM ? q->cDim : q->cNorm;
                    if (pass == 0) {
                        if (a == A_DIM) continue;
                        SetTextColor(h, q->cGlow);
                        ExtTextOutW(h, px - 1, py, 0, NULL, run, n, dxs);
                        ExtTextOutW(h, px + 1, py, 0, NULL, run, n, dxs);
                        continue;
                    }
                }
                SetTextColor(h, col);
                ExtTextOutW(h, px, py, 0, NULL, run, n, dxs);
            }
        }
    }
    /* Hercules graphics layers */
    for (i = 0; i < q->nw; i++) {
        Win *w = &q->win[i];
        int px, py, k, n;
        BITMAPINFO bi;
        if (!w->hb || !w->hw) continue;
        if (w->hy < rmin || w->hy + w->hh > rmax) continue;
        n = w->hbw * w->hbh;
        if (n > tmpN) { free(tmp); tmp = (DWORD *)malloc(sizeof(DWORD) * n); tmpN = tmp ? n : 0; }
        if (!tmp) continue;
        for (k = 0; k < n; k++) tmp[k] = q->hpal[w->hb[k]];
        px = q->ox + dx + w->hx * q->cw;
        py = q->oy + dy + w->hy * q->ch;
        memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w->hbw;
        bi.bmiHeader.biHeight = -w->hbh;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(h, COLORONCOLOR);
        StretchDIBits(h, px, py, w->hbw * w->hsx, w->hbh * w->hsy, 0, 0, w->hbw, w->hbh, tmp, &bi, DIB_RGB_COLORS, SRCCOPY);
    }
    /* redraw beam */
    if (q->phase == 3 && rmax < q->rows) {
        int y = q->oy + dy + rmax * q->ch;
        SelectObject(h, q->pnBeam);
        MoveToEx(h, q->rc.left, y, NULL);
        LineTo(h, q->rc.right, y);
    }
    /* scanlines */
    if (g_scan && q->ch >= 12) {
        int y;
        SelectObject(h, q->pnScan);
        for (y = q->rc.top + 2; y < q->rc.bottom; y += 3) { MoveToEx(h, q->rc.left, y, NULL); LineTo(h, q->rc.right, y); }
    }
}
