/* Intelligence panels: dossier, cipher, vector globe, satellite tracking, process monitor, intercept */

/* ----------------------------------------------------------------- dossier */
static const char *NATS[] = { "AUSTRIAN", "BULGARIAN", "SWISS", "PORTUGUESE", "ITALIAN", "EAST GERMAN", "TURKISH", "MONEGASQUE", "UNKNOWN", "STATELESS" };
static const char *AFFS[] = { "FREELANCE", "SYNDICATE 7", "UNKNOWN", "BLACK LOTUS", "THE COUNCIL", "DOUBLE - UNCONFIRMED", "FORMER ALLY" };
static const char *DSTAT[] = { "ACTIVE", "AT LARGE", "UNDER WATCH", "IN CUSTODY", "PRESUMED DEAD" };
static const char *NOTES[] = {
    "Subject favours casinos and fast cars. Speaks %d languages.",
    "Known to carry a modified %s. Approach with caution.",
    "Last contact made via dead drop in %s. No further activity.",
    "Expert marksman. Uses aliases beginning with the letter %c.",
    "Possible link to the %s incident. File cross-referenced.",
    "Subject has a fondness for orchids and %s wine.",
};

static void NewDossier(Q *q)
{
    unsigned *r = &q->rng;
    q->dsSubj = Ri(r, NBIRDS); q->dsCity = Ri(r, NCITY); q->dsNat = Ri(r, 10); q->dsAff = Ri(r, 7);
    q->dsStat = Ri(r, 5); q->dsAge = 28 + Ri(r, 30); q->dsSeed = Rnd(r); q->dsT = 0;
}

static void UpdateDossier(Q *q, double sdt)
{
    q->dsT += sdt;
    if (q->dsT > 14) NewDossier(q);
}

static void DrawDossier(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int ph = IMIN(12, hh - 4), pw = IMIN(ww / 3, (int)(ph * q->ch / (double)q->cw * 0.85)), i, j, fx, fy, n;
    int blink = fmod(q->t, 0.8) < 0.5;
    double reveal = q->dsT * 30;
    unsigned s = q->dsSeed;
    char line[120];
    (void)w;
    PutS(q, x, y, blink ? A_REV : A_BRIGHT, " TOP SECRET // EYES ONLY ");
    if (ww > 44) PutF(q, x + ww - 14, y, A_DIM, "FILE %02d-%04d", 70 + (int)(s % 17), (int)(s >> 8) % 10000);
    /* photo: generic head-and-shoulders silhouette, computed in pixel space so it keeps its shape */
    for (j = 0; j < ph; j++)
        for (i = 0; i < pw; i++) {
            double PW = pw * q->cw, PH = ph * q->ch, px = (i + 0.5) * q->cw - PW / 2, py = (j + 0.5) * q->ch;
            double hr = PH * 0.24, hd = (px * px) / (hr * hr * 0.72) + ((py - PH * 0.36) * (py - PH * 0.36)) / (hr * hr);
            int body = py > PH * 0.70 && fabs(px) < PW * 0.16 + (py - PH * 0.70) * 1.5;
            int neck = py > PH * 0.55 && py <= PH * 0.74 && fabs(px) < PW * 0.09;
            WCHAR c = ' ';
            int a = A_DIM;
            if (j * 3 > reveal) { c = (Hash3(i, j, (unsigned)(q->t * 20)) % 3) ? B_LITE : ' '; }
            else if (hd < 0.8 || body || neck) { c = B_DARK; a = A_NORM; }
            else if (hd < 1.0) { c = B_MED; a = A_NORM; }
            else if (Hash3(i, j, s) % 7 == 0) c = B_LITE;
            Put(q, x + 1 + i, y + 2 + j, c, a);
        }
    for (i = 0; i < pw + 2; i++) { Put(q, x + i, y + 1, C_H, A_DIM); Put(q, x + i, y + 2 + ph, C_H, A_DIM); }
    for (j = 0; j < ph; j++) { Put(q, x, y + 2 + j, C_V, A_DIM); Put(q, x + pw + 1, y + 2 + j, C_V, A_DIM); }
    PutF(q, x + 1, y + 3 + ph, A_DIM, "SURV PHOTO %03d", (int)(s % 997));
    /* fields */
    fx = x + pw + 4; fy = y + 2;
    {
        const char *lbl[8] = { "CODENAME", "TRUE NAME", "NATIONALITY", "AGE", "LAST SEEN", "AFFILIATION", "STATUS", "THREAT" };
        for (i = 0; i < 8 && fy + i < y + hh; i++) {
            int shown = (int)(reveal - i * 12);
            if (shown <= 0) continue;
            PutF(q, fx, fy + i, A_DIM, "%-12s", lbl[i]);
            switch (i) {
            case 0: _snprintf(line, sizeof line, "%s", BIRDS[q->dsSubj]); break;
            case 2: _snprintf(line, sizeof line, "%s", NATS[q->dsNat]); break;
            case 3: _snprintf(line, sizeof line, "%d (EST.)", q->dsAge); break;
            case 4: _snprintf(line, sizeof line, "%s, %02d%02dZ", CITIES[q->dsCity].name, (int)(s % 24), (int)(s >> 5) % 60); break;
            case 5: _snprintf(line, sizeof line, "%s", AFFS[q->dsAff]); break;
            case 6: _snprintf(line, sizeof line, "%s", DSTAT[q->dsStat]); break;
            default: line[0] = 0;
            }
            line[sizeof line - 1] = 0;
            if (i == 1) { for (j = 0; j < IMIN(shown, 16); j++) Put(q, fx + 13 + j, fy + i, B_FULL, A_NORM); }
            else if (i == 7) Bar(q, fx + 13, fy + i, IMIN(16, shown), 0.35 + (s % 60) / 100.0, A_BRIGHT);
            else {
                line[IMIN((int)strlen(line), shown)] = 0;
                PutS(q, fx + 13, fy + i, i == 0 ? A_BRIGHT : A_NORM, line);
            }
        }
    }
    /* notes with redactions */
    n = 0;
    for (i = 0; i < 3 && y + ph + 5 + i < y + hh; i++) {
        unsigned hs = Hash3((int)s, i, 3);
        int k, len, shown = (int)(reveal - 100 - i * 40);
        char nb[120];
        if (shown <= 0) break;
        switch ((Hash3((int)s, 0, 3) + i) % 6) {
        case 0: _snprintf(nb, sizeof nb, NOTES[0], 3 + (int)(hs % 5)); break;
        case 1: _snprintf(nb, sizeof nb, NOTES[1], (hs & 1) ? "walking stick" : "cigarette case"); break;
        case 2: _snprintf(nb, sizeof nb, NOTES[2], CITIES[hs % NCITY].name); break;
        case 3: _snprintf(nb, sizeof nb, NOTES[3], 'A' + (int)(hs % 26)); break;
        case 4: _snprintf(nb, sizeof nb, NOTES[4], CITIES[(hs >> 4) % NCITY].name); break;
        default: _snprintf(nb, sizeof nb, NOTES[5], (hs & 1) ? "Hungarian" : "Portuguese"); break;
        }
        nb[sizeof nb - 1] = 0;
        len = IMIN((int)strlen(nb), IMIN(shown, ww));
        for (k = 0; k < len; k++) {
            int red = (Hash3(k / 6, i, s) % 5 == 0) && nb[k] != ' ';
            Put(q, x + k, y + ph + 5 + i, red ? B_FULL : (WCHAR)(unsigned char)nb[k], red ? A_NORM : A_NORM);
        }
        n++;
    }
    (void)n;
}

/* ------------------------------------------------------------------ cipher */
static const char *PLAIN[] = {
    "PACKAGE ARRIVES ZURICH AT FOUR STOP CONTACT WEARS GREY GLOVES",
    "ABORT LISBON DROP STOP COURIER COMPROMISED STOP AWAIT ORDERS",
    "RENDEZVOUS PIER NINE AT MIDNIGHT STOP BRING THE CASE",
    "THE SWAN FLIES AT DAWN STOP REPEAT THE SWAN FLIES AT DAWN",
    "FUNDS MOVED THROUGH MONACO STOP DESTROY AFTER READING",
    "DOUBLE AGENT INSIDE VIENNA STATION STOP TRUST NO ONE",
    "EXTRACTION AT THE BORDER CROSSING TWO HOURS PAST MIDNIGHT",
    "NEW CIPHER KEY FOLLOWS BY HAND STOP BURN THE OLD PADS",
};
#define NPLAIN ((int)(sizeof PLAIN / sizeof *PLAIN))

static void NewCipher(Q *q)
{
    int i;
    const char *p = PLAIN[Ri(&q->rng, NPLAIN)];
    q->cpLen = (int)strlen(p);
    if (q->cpLen > 199) q->cpLen = 199;
    memcpy(q->cpPlain, p, q->cpLen);
    q->cpPlain[q->cpLen] = 0;
    for (i = 0; i < q->cpLen; i++) q->cpCiph[i] = (char)('A' + Ri(&q->rng, 26));
    q->cpCiph[q->cpLen] = 0;
    q->cpT = 0;
    q->cpKey = Rnd(&q->rng);
}

static void UpdateCipher(Q *q, double sdt)
{
    q->cpT += sdt;
    if (q->cpT > 4.0 + q->cpLen / 9.0 + 4.0) NewCipher(q);
}

static void DrawCipher(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int i, row, col, solved = (int)((q->cpT - 3.0) * 9), done = solved >= q->cpLen;
    double search = CLAMP01(q->cpT / 3.0);
    (void)w;
    PutF(q, x, y, A_NORM, "ALGORITHM  POLYALPHABETIC / ROTOR-5");
    PutS(q, x, y + 1, A_NORM, "KEYSPACE   ");
    Bar(q, x + 11, y + 1, IMIN(20, ww - 20), done ? 1 : search, A_NORM);
    PutF(q, x + 12 + IMIN(20, ww - 20), y + 1, A_BRIGHT, done ? "KEY %08X" : "%5.1f%%", done ? (unsigned)q->cpKey : search * 100);
    PutS(q, x, y + 3, A_DIM, "CIPHERTEXT:");
    /* ciphertext in 5-letter groups */
    row = y + 4; col = 0;
    for (i = 0; i < q->cpLen && row < y + hh / 2 + 1; i++) {
        if (q->cpPlain[i] == ' ') continue;
        if (col + 1 > ww) { row++; col = 0; }
        Put(q, x + col, row, (WCHAR)(unsigned char)q->cpCiph[i], A_DIM);
        col++;
        if (col % 6 == 5) col++;
    }
    row += 2;
    PutS(q, x, row, A_DIM, "PLAINTEXT:");
    row++; col = 0;
    for (i = 0; i < q->cpLen && row < y + hh; i++) {
        char c = q->cpPlain[i];
        int a = A_BRIGHT;
        if (i >= solved) { c = c == ' ' ? ' ' : (char)('A' + Ri(&q->rng, 26)); a = A_DIM; }
        if (i == solved) a = A_REV;
        if (col >= ww) { row++; col = 0; }
        if (row < y + hh) Put(q, x + col, row, (WCHAR)(unsigned char)c, a);
        col++;
    }
    if (done && row + 2 < y + hh) PutS(q, x, row + 2, fmod(q->t, 0.6) < 0.4 ? A_REV : A_BRIGHT, " DECRYPTION COMPLETE ");
}

/* -------------------------------------------------------------- vector globe */
static void UpdateGlobe(Q *q, double sdt) { q->gbRot += sdt * 9; }

static void DrawGlobe(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int ty;
    if (w->hb) {
        double W = w->hbw * w->hsx, H = w->hbh * w->hsy, R = IMIN(W, H) * 0.40, cx = W / 2, cy = H / 2;
        double rl = q->gbRot * D2R, crl = cos(rl), srl = sin(rl), tilt = 22 * D2R, ct = cos(tilt), st = sin(tilt);
        int c, i, k;
#define GP(lat, lon, bx, by, vis) do { double gcl_ = cos((lat) * D2R), gX_ = gcl_ * sin((lon) * D2R), gY_ = sin((lat) * D2R), gZ_ = gcl_ * cos((lon) * D2R); \
        double gx1_ = gX_ * crl - gZ_ * srl, gz1_ = gX_ * srl + gZ_ * crl, gy2_ = gY_ * ct - gz1_ * st, gz2_ = gY_ * st + gz1_ * ct; \
        bx = (int)((cx + gx1_ * R) / w->hsx); by = (int)((cy - gy2_ * R) / w->hsy); vis = gz2_ > 0; } while (0)
        HDecay(w, 0.5);
        for (i = 0; i < 72; i++) {
            int x0 = (int)((cx + cos(i * PI / 36) * R) / w->hsx), y0 = (int)((cy + sin(i * PI / 36) * R) / w->hsy);
            int x1 = (int)((cx + cos((i + 1) * PI / 36) * R) / w->hsx), y1 = (int)((cy + sin((i + 1) * PI / 36) * R) / w->hsy);
            HLine(w, x0, y0, x1, y1, 200);
        }
        for (k = -60; k <= 60; k += 30)
            for (i = 0; i < 72; i++) {
                int x0, y0, v0, x1, y1, v1;
                GP(k, i * 5.0, x0, y0, v0); GP(k, i * 5.0 + 5, x1, y1, v1);
                if (v0 && v1) HDotLine(w, x0, y0, x1, y1, 120);
            }
        for (k = 0; k < 360; k += 30)
            for (i = -18; i < 18; i++) {
                int x0, y0, v0, x1, y1, v1;
                GP(i * 5.0, k, x0, y0, v0); GP(i * 5.0 + 5, k, x1, y1, v1);
                if (v0 && v1) HDotLine(w, x0, y0, x1, y1, 120);
            }
        for (c = 0; c < NCOAST; c++) {
            const CoastPoly *cp = &COAST[c];
            int segs = cp->closed ? cp->n : cp->n - 1;
            for (i = 0; i < segs; i++) {
                int x0, y0, v0, x1, y1, v1;
                GP(cp->p[i][1], cp->p[i][0], x0, y0, v0);
                GP(cp->p[(i + 1) % cp->n][1], cp->p[(i + 1) % cp->n][0], x1, y1, v1);
                if (v0 && v1) HLine(w, x0, y0, x1, y1, 255);
            }
        }
        /* orbit + satellite */
        {
            double a = q->t * 0.5;
            int px = 0, py = 0;
            for (i = 0; i <= 60; i++) {
                double an = i * 2 * PI / 60;
                int bx = (int)((cx + cos(an) * R * 1.35) / w->hsx), by = (int)((cy + sin(an) * R * 0.42 - cos(an) * R * 0.25) / w->hsy);
                if (i) HDotLine(w, px, py, bx, by, 150);
                px = bx; py = by;
            }
            px = (int)((cx + cos(a) * R * 1.35) / w->hsx); py = (int)((cy + sin(a) * R * 0.42 - cos(a) * R * 0.25) / w->hsy);
            HLine(w, px - 2, py, px + 2, py, 255); HLine(w, px, py - 2, px, py + 2, 255);
            HText(w, px + 4, py - 6, "ARGUS 4", 255);
        }
        HText(w, 2, 2, "PROJ ORTHO", 170);
#undef GP
    }
    ty = y + (w->hw ? w->hh : 0);
    PutF(q, x, ty, A_NORM, "CENTRAL MERIDIAN %+07.2f   TILT +22.0", fmod(q->gbRot + 180, 360.0) - 180);
    if (ty + 1 < y + hh) PutF(q, x, ty + 1, A_DIM, "ARGUS 4  ALT 35786 KM  INC 0.04  PERIOD 1436 MIN");
    (void)ww;
}

/* -------------------------------------------------------------- satellites */
static const char *STATIONS[] = { "ASCENSION", "DIEGO GARCIA", "OAKHANGER", "ALICE SPRINGS", "THULE", "KAENA POINT", "MAHE" };
static void UpdateSat(Q *q, double sdt) { q->stA += sdt * 0.35; }

static void DrawSat(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int side = ww * q->cw > hh * q->ch * 1.6 && ww - ww * 55 / 100 >= 37, gw = side ? ww * 55 / 100 : ww, gh = side ? hh : hh - 7, i, j, k;
    double cx = x + gw / 2.0, cy = y + gh / 2.0, R = IMIN(gw * q->cw, gh * q->ch) * 0.22;
    double ox = R * 2.0, oy = R * 1.0;
    (void)w;
    if (gh >= 6) {
        for (j = 0; j < gh; j++)
            for (i = 0; i < gw; i++) {
                double px = (x + i + 0.5 - cx) * q->cw, py = (y + j + 0.5 - cy) * q->ch, d = sqrt(px * px + py * py);
                if (d < R - q->ch * 0.4) Put(q, x + i, y + j, ((i + j) % 3) ? ':' : '.', A_DIM);
                else if (d < R + q->ch * 0.2) Put(q, x + i, y + j, '#', A_NORM);
            }
        for (k = 0; k < 120; k++) {
            double a = k * 2 * PI / 120;
            int px = (int)(cx + cos(a) * ox / q->cw), py = (int)(cy + sin(a) * oy / q->ch - cos(a) * oy * 0.4 / q->ch);
            double back = sin(a) < 0 && fabs(cos(a) * ox) < R;
            if (!back) Put(q, px, py, '.', A_DIM);
        }
        for (k = 0; k < 8; k++) {
            double a = q->stA - k * 0.06;
            int px = (int)(cx + cos(a) * ox / q->cw), py = (int)(cy + sin(a) * oy / q->ch - cos(a) * oy * 0.4 / q->ch);
            Put(q, px, py, k == 0 ? B_SQ : '*', k == 0 ? A_BRIGHT : (k < 4 ? A_NORM : A_DIM));
            if (k == 0) PutS(q, px + 2, py, A_BRIGHT, "ARGUS 4");
        }
    }
    {
        int tx = side ? x + gw + 1 : x, ty = side ? y : y + gh, n = side ? hh - 2 : 6, rem;
        double period = 2 * PI / 0.35;
        PutS(q, tx, ty, A_REV, " STATION       AOS     LOS     EL ");
        for (i = 0; i < n - 1 && i < 7; i++) {
            double t0 = fmod(q->stA / 0.35 + i * 11.0, period * 2);
            rem = (int)(period * 2 - t0) + i * 17;
            PutF(q, tx, ty + 1 + i, i == 0 ? A_BRIGHT : A_NORM, " %-13s %02d:%02d   %02d:%02d   %2d", STATIONS[i], (rem / 60) % 60, rem % 60,
                 ((rem + 9 * 60) / 60) % 60, (rem + 25) % 60, 12 + (i * 17) % 70);
        }
        if (side && ty + n < y + hh) PutF(q, tx, ty + n, fmod(q->t, 1.0) < 0.6 ? A_BRIGHT : A_DIM, " UPLINK: %s", fmod(q->stA, 2 * PI) < PI ? "ACQUIRED" : "STANDBY");
    }
}

/* ---------------------------------------------------------------- top */
static void UpdateTop(Q *q, double sdt)
{
    int i, j;
    q->tpAcc += sdt;
    if (q->tpAcc < 1.0) return;
    q->tpAcc = 0;
    for (i = 0; i < 16; i++) {
        q->tpCpu[i] = CLAMP01(q->tpCpu[i] + (Rf(&q->rng) - 0.5) * 0.15) * (i < 4 ? 1 : 0.4);
        q->tpTime[i] += q->tpCpu[i];
        q->tpOrder[i] = i;
    }
    for (i = 0; i < 16; i++)
        for (j = i + 1; j < 16; j++)
            if (q->tpCpu[q->tpOrder[j]] > q->tpCpu[q->tpOrder[i]]) { int t = q->tpOrder[i]; q->tpOrder[i] = q->tpOrder[j]; q->tpOrder[j] = t; }
    for (i = 0; i < 3; i++) q->tpLoad[i] += ((0.3 + Rf(&q->rng) * 1.2) - q->tpLoad[i]) * (0.3 / (i + 1));
}

static void DrawTop(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int i, full = ww >= 72;
    double tot = 0;
    (void)w;
    for (i = 0; i < 16; i++) tot += q->tpCpu[i];
    PutF(q, x, y, A_NORM, "load averages: %4.2f, %4.2f, %4.2f", q->tpLoad[0], q->tpLoad[1], q->tpLoad[2]);
    PutF(q, x, y + 1, A_NORM, "%d processes: %d running, %d sleeping", 41 + (int)(q->t) % 7, 1 + (int)tot, 38);
    PutF(q, x, y + 2, A_NORM, "Cpu states: %4.1f%% user, %4.1f%% system, %4.1f%% idle", tot * 18, tot * 6, IMAX(0.0, 100 - tot * 24));
    PutF(q, x, y + 3, A_NORM, "Memory: 7680K real, %dK free  Swap: %dK in use", 400 + (int)(q->tpLoad[0] * 300), 2048 + (int)(q->tpLoad[1] * 512));
    PutS(q, x, y + 5, A_REV, full ? "  PID USERNAME PRI NICE   SIZE   RES STATE   TIME   WCPU    CPU COMMAND  "
                                  : "  PID USER     STATE   TIME    CPU COMMAND  ");
    Fill(q, x + (full ? 73 : 43), y + 5, ww, ' ', A_REV);
    for (i = 0; i < 16 && y + 6 + i < y + hh; i++) {
        int k = q->tpOrder[i];
        const char *u = k % 5 == 0 ? "root" : k % 3 == 0 ? "daemon" : "q";
        if (full)
            PutF(q, x, y + 6 + i, i < 3 ? A_BRIGHT : A_NORM, "%5d %-8s %3d %4d %5dK %4dK %-5s %3d:%02d %5.2f%% %5.2f%% %s",
                 q->tpPid[k], u, 20 + k % 12, 0, 120 + k * 37, 40 + k * 13, q->tpCpu[k] > 0.3 ? "run" : "sleep",
                 (int)q->tpTime[k] / 60, (int)q->tpTime[k] % 60, q->tpCpu[k] * 100, q->tpCpu[k] * 92, PROCS[k]);
        else
            PutF(q, x, y + 6 + i, i < 3 ? A_BRIGHT : A_NORM, "%5d %-8s %-5s %3d:%02d %5.2f%% %s", q->tpPid[k], u,
                 q->tpCpu[k] > 0.3 ? "run" : "sleep", (int)q->tpTime[k] / 60, (int)q->tpTime[k] % 60, q->tpCpu[k] * 100, PROCS[k]);
    }
}

/* ------------------------------------------------------------- intercept */
static const char *LINES_A[] = { "Is the line clean?", "The shipment is late.", "He knows about Vienna.", "Use the other route.",
    "Our friend wants more money.", "The orchid has bloomed.", "Meet me where we lost the chess game.", "Burn the ledger.",
    "Tell him the price has doubled.", "The boat leaves at six." };
static const char *LINES_B[] = { "As clean as Zurich.", "Then we wait.", "Impossible.", "Too risky.", "Pay him.",
    "Understood.", "Not on this line.", "Already done.", "He will not like that.", "I will be there." };

static void UpdateIntercept(Q *q, double sdt)
{
    q->ic.cps = 22;
    TtyUpdate(&q->ic, sdt, &q->rng);
    if (TtyIdle(&q->ic)) {
        unsigned *r = &q->rng;
        int s = (int)(q->t * 2.5) % 3600;
        switch (Ri(r, 9)) {
        case 0: TtyFeed(&q->ic, "\5[%02d:%02d] [UNINTELLIGIBLE - %d SEC]\6\n\3", s / 60, s % 60, 2 + Ri(r, 8)); break;
        case 1: TtyFeed(&q->ic, "\5[%02d:%02d] [BACKGROUND: TRAIN STATION]\6\n\3", s / 60, s % 60); break;
        default:
            TtyFeed(&q->ic, "\4[%02d:%02d] A:\6 %s\n\3\4[%02d:%02d] B:\6 %s\n\3", s / 60, s % 60, LINES_A[Ri(r, 10)], s / 60, (s + 3) % 60, LINES_B[Ri(r, 10)]);
        }
    }
}

static void DrawIntercept(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int lv = (int)((0.5 + 0.5 * sin(q->t * 7) * sin(q->t * 2.3)) * 12), i;
    (void)w;
    PutF(q, x, y, A_NORM, "LINE 7  %s -> %s", CITIES[(int)(q->t / 30) % NCITY].name, CITIES[((int)(q->t / 30) + 5) % NCITY].name);
    PutS(q, x, y + 1, A_NORM, "TRACE ");
    Bar(q, x + 6, y + 1, IMIN(20, ww - 24), fmod(q->t / 25, 1.0), A_BRIGHT);
    PutS(q, x + IMIN(20, ww - 24) + 7, y + 1, A_NORM, "LVL ");
    for (i = 0; i < 12; i++) Put(q, x + IMIN(20, ww - 24) + 11 + i, y + 1, i < lv ? '|' : '.', i < lv ? (i > 9 ? A_BRIGHT : A_NORM) : A_DIM);
    Fill(q, x, y + 2, ww, C_H, A_DIM);
    TtyDraw(q, &q->ic, x, y + 3, ww, hh - 3, 0);
}
