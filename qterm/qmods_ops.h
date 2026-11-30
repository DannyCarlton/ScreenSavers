/* Field operations panels: shell, world map, telex, radar, access, mission clock */

/* ------------------------------------------------------------------- shell */
static const char *FILES[] = { "dossier.%03d", "gadget.c", "laser.h", "uplink.sh", "cipher.key", "telex.log", "core",
    "a.out", "schematic.plt", "orbit.dat", "agents.db", "watchlist", "Makefile", "README" };
static const char *PROCS[] = { "qmond", "cryptd", "uplinkd", "sigintd", "telexd", "gadgetd", "radard", "mapd", "voxid",
    "csh", "vi", "cc", "telnetd", "lpd", "cron", "update" };
#define NPROCS ((int)(sizeof PROCS / sizeof *PROCS))

static void ShellScript(Q *q)
{
    Tty *t = &q->sh;
    unsigned *r = &q->rng;
    int i, n;
    static int hist = 100;
    const char *bird = BIRDS[Ri(r, NBIRDS)];
    const char *city = CITIES[Ri(r, NCITY)].name;
    hist++;
    TtyFeed(t, "\4q@%s[%d]%% \6\1", q->host, hist);
    switch (Ri(r, 11)) {
    case 0:
        TtyFeed(t, "ls -l /usr/q/proj\n\2total %d\n", 40 + Ri(r, 900));
        n = 5 + Ri(r, 5);
        for (i = 0; i < n; i++) {
            char nm[32];
            _snprintf(nm, sizeof nm, FILES[Ri(r, 14)], Ri(r, 999)); nm[31] = 0;
            TtyFeed(t, "-rw-r-----  1 q  ops  %7d Nov %2d  198%d %s\n", Ri(r, 400000), 1 + Ri(r, 30), 3 + Ri(r, 6), nm);
        }
        break;
    case 1:
        TtyFeed(t, "ps -ax\n\2  PID TT STAT  TIME COMMAND\n");
        n = 6 + Ri(r, 5);
        for (i = 0; i < n; i++) TtyFeed(t, "%5d %s %s %3d:%02d %s\n", 100 + Ri(r, 30000), Ri(r, 3) ? "?? " : "p3 ",
                                       Ri(r, 4) ? "S  " : "R  ", Ri(r, 99), Ri(r, 60), PROCS[Ri(r, NPROCS)]);
        break;
    case 2:
        TtyFeed(t, "finger %s\n\2Login name: %-12s In real life: \7[REDACTED]\6\n", bird, bird);
        TtyFeed(t, "Directory: /usr/field/%-12s Shell: /bin/csh\n", bird);
        TtyFeed(t, "On since Nov 30 %02d:%02d on ttyp%d from %s\n", Ri(r, 24), Ri(r, 60), Ri(r, 9), city);
        TtyFeed(t, "%s\n", Ri(r, 2) ? "No Plan." : "Plan: \5do not discuss over open line\6");
        break;
    case 3: {
        const char *mods[] = { "laser", "detonator", "homing", "cipher", "periscope", "grapple" };
        n = 3 + Ri(r, 3);
        TtyFeed(t, "make prototype\n\2");
        for (i = 0; i < n; i++) TtyFeed(t, "cc -O -c %s.c\n", mods[(i + Ri(r, 6)) % 6]);
        TtyFeed(t, "ld -o proto *.o -lm -lcrypt\n");
        if (Ri(r, 5) == 0) TtyFeed(t, "\4*** Error code 1\6\nStop.\n");
        else TtyFeed(t, "\4*** prototype: build complete\6\n");
        break; }
    case 4: {
        int a = Ri(r, 200) + 10, b = Ri(r, 255), c = Ri(r, 255), d = Ri(r, 255);
        TtyFeed(t, "ping relay-%s\n\2PING relay-%s: 56 data bytes\n", city, city);
        for (i = 0; i < 4; i++) TtyFeed(t, "64 bytes from %d.%d.%d.%d: icmp_seq=%d ttl=%d time=%d ms\n", a, b, c, d, i, 30 + Ri(r, 30), 80 + Ri(r, 400));
        TtyFeed(t, "\3----relay-%s PING Statistics----\n4 packets transmitted, 4 packets received, 0%% packet loss\n", city);
        break; }
    case 5:
        TtyFeed(t, "netstat -a\n\2Active Internet connections\nProto Recv-Q Send-Q  Local Address    Foreign Address   (state)\n");
        n = 4 + Ri(r, 4);
        for (i = 0; i < n; i++) TtyFeed(t, "tcp        0      0  %s.%-5d  %-10s.%-5d ESTABLISHED\n", q->host, 1000 + Ri(r, 9000), CITIES[Ri(r, NCITY)].name, Ri(r, 9000));
        break;
    case 6:
        TtyFeed(t, "cat /etc/motd\n\2""4.3 BSD UNIX #7: Thu Nov 27 22:41:09 GMT 1986\n\n\4   QUARTERMASTER SYSTEMS - AUTHORIZED PERSONNEL ONLY\6\n   All sessions are recorded.\n\n");
        break;
    case 7:
        TtyFeed(t, "uuencode plans.tar plans.tar\n\2begin 644 plans.tar\n");
        n = 4 + Ri(r, 4);
        for (i = 0; i < n; i++) {
            char l[64];
            int k;
            l[0] = 'M';
            for (k = 1; k < 61; k++) l[k] = (char)(33 + Ri(r, 63));
            l[61] = 0;
            TtyFeed(t, "%s\n", l);
        }
        TtyFeed(t, "`\nend\n");
        break;
    case 8:
        TtyFeed(t, "who\n\2");
        n = 3 + Ri(r, 4);
        TtyFeed(t, "q        console Nov 30 06:%02d\n", Ri(r, 60));
        for (i = 0; i < n; i++) TtyFeed(t, "%-8.8s ttyp%d   Nov 30 %02d:%02d   (%s)\n", BIRDS[Ri(r, NBIRDS)], Ri(r, 9), Ri(r, 24), Ri(r, 60), CITIES[Ri(r, NCITY)].name);
        break;
    case 9:
        TtyFeed(t, "grep -i %s /usr/intel/*\n\2", bird);
        n = 2 + Ri(r, 4);
        for (i = 0; i < n; i++) TtyFeed(t, "/usr/intel/rpt.%03d: ... %s sighted near %s, %02d%02dZ ...\n", Ri(r, 999), bird, CITIES[Ri(r, NCITY)].name, Ri(r, 24), Ri(r, 60));
        break;
    default:
        TtyFeed(t, "tail /var/log/perimeter\n\2");
        n = 5 + Ri(r, 4);
        for (i = 0; i < n; i++) TtyFeed(t, "Nov 30 %02d:%02d:%02d gate%d: badge %05d %s\n", Ri(r, 24), Ri(r, 60), Ri(r, 60), Ri(r, 9), Ri(r, 99999),
                                       Ri(r, 9) ? "accepted" : "\4REJECTED\6");
        break;
    }
    TtyFeed(t, "\3");
}

static void UpdateShell(Q *q, double sdt)
{
    TtyUpdate(&q->sh, sdt, &q->rng);
    if (TtyIdle(&q->sh)) ShellScript(q);
}

static void DrawShell(Q *q, Win *w, int x, int y, int ww, int hh)
{
    (void)w;
    TtyDraw(q, &q->sh, x, y, ww, hh, 1);
}

/* --------------------------------------------------------------------- map */
static int LandAt(double lat, double lon)
{
    int c, i, in = 0;
    if (lat < -68) return 1;
    for (c = 0; c < NCOAST; c++) {
        const CoastPoly *cp = &COAST[c];
        if (!cp->closed) continue;
        for (i = 0; i < cp->n; i++) {
            double x0 = cp->p[i][0], y0 = cp->p[i][1], x1 = cp->p[(i + 1) % cp->n][0], y1 = cp->p[(i + 1) % cp->n][1];
            if ((y0 > lat) != (y1 > lat) && lon < x0 + (lat - y0) * (x1 - x0) / (y1 - y0)) in = !in;
        }
    }
    return in;
}

static void MapRoute(Q *q)
{
    q->mapFrom = q->mapTo >= 0 ? q->mapTo : Ri(&q->rng, NCITY);
    do q->mapTo = Ri(&q->rng, NCITY); while (q->mapTo == q->mapFrom);
    q->mapSubj = Ri(&q->rng, NBIRDS);
    q->mapP = 0;
}

static void UpdateMap(Q *q, double sdt)
{
    q->mapP += sdt * 0.07;
    if (q->mapP > 1.35) MapRoute(q);
}

static void DrawMap(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int mh = hh - 2, mw, i, j, mx0, extra;
    double lat0 = 78, lat1 = -58;
    const City *a = &CITIES[q->mapFrom], *b = &CITIES[q->mapTo];
    double p = IMIN(1.0, q->mapP), dl;
    int blink = fmod(q->t, 0.7) < 0.4;
    (void)w;
    /* keep the equirectangular map at its natural shape (360:136 degrees) */
    mw = ww;
    if (mh * q->ch * 2.6 < mw * q->cw) mw = (int)(mh * q->ch * 2.6 / q->cw);
    if (mw * q->cw / 2.6 < mh * q->ch) mh = (int)(mw * q->cw / 2.6 / q->ch);
    if (mh < 5 || mw < 20) return;
    mx0 = x + (ww - mw) / 2;
    extra = hh - 2 - mh;
    if (q->mapW != mw || q->mapH != mh || !q->mapMask) {
        free(q->mapMask);
        q->mapMask = (unsigned char *)calloc((size_t)mw * mh, 1);
        q->mapW = mw; q->mapH = mh;
        for (j = 0; j < mh; j++)
            for (i = 0; i < mw; i++) {
                double lon = -180 + (i + 0.5) * 360.0 / mw, lat = lat0 + (j + 0.5) * (lat1 - lat0) / mh;
                q->mapMask[j * mw + i] = (unsigned char)LandAt(lat, lon);
            }
    }
    for (j = 0; j < mh; j++)
        for (i = 0; i < mw; i++) {
            int land = q->mapMask[j * mw + i];
            double lon = -180 + (i + 0.5) * 360.0 / mw, lat = lat0 + (j + 0.5) * (lat1 - lat0) / mh;
            int gx = fabs(fmod(lon + 180 + 1e-6, 30.0)) < 360.0 / mw, gy = fabs(fmod(lat + 90 + 1e-6, 30.0)) < (lat0 - lat1) / mh;
            if (land) {
                int coast = (i > 0 && !q->mapMask[j * mw + i - 1]) || (i < mw - 1 && !q->mapMask[j * mw + i + 1]) ||
                            (j > 0 && !q->mapMask[(j - 1) * mw + i]) || (j < mh - 1 && !q->mapMask[(j + 1) * mw + i]);
                Put(q, mx0 + i, y + j, coast ? '#' : ':', coast ? A_NORM : A_DIM);
            } else if (gx && gy) Put(q, mx0 + i, y + j, '+', A_DIM);
            else if ((gx && j % 2 == 0) || (gy && i % 3 == 0)) Put(q, mx0 + i, y + j, '.', A_DIM);
        }
#define MX(lon) (mx0 + (int)(((lon) + 180) / 360.0 * mw))
#define MY(lat) (y + (int)(((lat) - lat0) / (lat1 - lat0) * mh))
    dl = b->lon - a->lon;
    if (dl > 180) dl -= 360;
    if (dl < -180) dl += 360;
    for (i = 0; i <= 60; i++) {
        double f = i / 60.0, lon = a->lon + dl * f, lat = a->lat + (b->lat - a->lat) * f + sin(f * PI) * 8;
        if (lon > 180) lon -= 360;
        if (lon < -180) lon += 360;
        if (f <= p) Put(q, MX(lon), MY(lat), f > p - 0.03 ? '@' : '*', f > p - 0.03 ? A_BRIGHT : A_NORM);
    }
    Put(q, MX(a->lon), MY(a->lat), 'O', A_BRIGHT);
    PutS(q, MX(a->lon) + 2, MY(a->lat), A_NORM, a->name);
    Put(q, MX(b->lon), MY(b->lat), 'X', blink ? A_BRIGHT : A_DIM);
    PutS(q, MX(b->lon) + 2, MY(b->lat), A_BRIGHT, b->name);
    /* leftover rows: recent position fixes */
    for (i = 0; i < extra - 1; i++) {
        double f = IMAX(0.0, p - i * 0.04), lon = a->lon + dl * f, lat = a->lat + (b->lat - a->lat) * f + sin(f * PI) * 8;
        PutF(q, x, y + mh + 1 + i, i == 0 ? A_BRIGHT : A_DIM, "FIX %02d  LAT %+07.2f  LON %+08.2f  ERR %3dM", 40 - i, lat, lon, 4 + (int)(Hash3(i, (int)(p * 100), 5) % 40));
    }
#undef MX
#undef MY
    Fill(q, x, y + hh - 2, ww, C_H, A_DIM);
    {
        char lb[120];
        _snprintf(lb, sizeof lb, "SUBJECT %s  %s -> %s", BIRDS[q->mapSubj], a->name, b->name);
        lb[119] = 0;
        if ((int)strlen(lb) > ww - 24) lb[IMAX(0, ww - 24)] = 0;
        PutS(q, x, y + hh - 1, A_NORM, lb);
    }
    PutF(q, x + ww - 22, y + hh - 1, q->mapP >= 1 && blink ? A_REV : A_BRIGHT, q->mapP >= 1 ? " ** SUBJECT ARRIVED ** " : "ETA %02d:%02d  FIX %3d%% ",
         (int)((1 - p) * 300) / 60, (int)((1 - p) * 300) % 60, (int)(p * 100));
}

/* ------------------------------------------------------------------- telex */
static const char *TXBODY[] = {
    "PACKAGE ARRIVES ZURICH 0400 STOP CONTACT WEARS GREY GLOVES",
    "ABORT LISBON DROP STOP COURIER COMPROMISED STOP AWAIT INSTRUCTIONS",
    "RENDEZVOUS PIER NINE MIDNIGHT STOP BRING THE CASE STOP COME ALONE",
    "SUBJECT BOARDED NIGHT TRAIN TO VIENNA STOP COMPARTMENT ELEVEN",
    "THE SWAN FLIES AT DAWN STOP REPEAT THE SWAN FLIES AT DAWN",
    "FUNDS MOVED VIA MONACO STOP DESTROY THIS MESSAGE AFTER READING",
    "SATELLITE CODES CHANGED STOP NEW KEY FOLLOWS BY HAND COURIER",
    "PROTOTYPE REQUIRED IN ISTANBUL BY FRIDAY STOP DO NOT FLY COMMERCIAL",
    "DEFECTOR REQUESTS EXTRACTION STOP SIGNAL IS THREE KNOCKS THEN TWO",
    "CASINO MEETING CONFIRMED STOP TABLE SEVEN STOP STAKES ARE HIGH",
    "WATCH ON HARBOUR LIFTED STOP VESSEL SAILS ON THE MORNING TIDE",
};
#define NTX ((int)(sizeof TXBODY / sizeof *TXBODY))

static void UpdateTelex(Q *q, double sdt)
{
    q->tx.cps = 14;
    TtyUpdate(&q->tx, sdt, &q->rng);
    if (TtyIdle(&q->tx)) {
        unsigned *r = &q->rng;
        const char *body = TXBODY[Ri(r, NTX)];
        char line[80];
        int col = 0, i = 0;
        TtyFeed(&q->tx, "\4ZCZC QMA%03d %s\6\nPRIORITY FLASH\nFM CONTROL\nTO QUARTERMASTER\nBT\n", Ri(r, 999), CITIES[Ri(r, NCITY)].name);
        /* wrap body at 34 columns */
        while (body[i]) {
            int k = 0;
            while (body[i + k] && body[i + k] != ' ') k++;
            if (col + k > 34) { line[col] = 0; TtyFeed(&q->tx, "%s\n", line); col = 0; }
            memcpy(line + col, body + i, k); col += k;
            i += k;
            if (body[i] == ' ') { line[col++] = ' '; i++; }
        }
        line[col] = 0;
        TtyFeed(&q->tx, "%s STOP\nBT\nNNNN\n\3\n", line);
    }
}

static void DrawTelex(Q *q, Win *w, int x, int y, int ww, int hh)
{
    (void)w;
    TtyDraw(q, &q->tx, x + 1, y, ww - 1, hh, 1);
}

/* ------------------------------------------------------------------- radar */
static void UpdateRadar(Q *q, double sdt)
{
    int i;
    double prev = q->rdSweep, ds = sdt * 70;
    q->rdSweep = fmod(q->rdSweep + ds, 360.0);
    for (i = 0; i < 8; i++) {
        double df = fmod(q->rdA[i] - prev + 720.0, 360.0);
        if (df <= ds) q->rdI[i] = 1;
        q->rdI[i] -= sdt * 0.25;
        if (q->rdI[i] < 0) {
            q->rdI[i] = 0;
            if (Rf(&q->rng) < sdt * 0.2) { q->rdA[i] = Rf(&q->rng) * 360; q->rdR[i] = 0.2 + Rf(&q->rng) * 0.75; q->rdId[i] = Ri(&q->rng, 99); }
        }
        q->rdA[i] = fmod(q->rdA[i] + sdt * 2, 360.0);
    }
}

static void DrawRadar(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int gh = hh - 1, i, j, n = 0;
    double cx = x + ww / 2.0, cy = y + gh / 2.0, R = IMIN(ww * q->cw, gh * q->ch) / 2.0 - q->ch * 0.5;
    (void)w;
    for (j = 0; j < gh; j++)
        for (i = 0; i < ww; i++) {
            double px = (x + i + 0.5 - cx) * q->cw, py = (y + j + 0.5 - cy) * q->ch, d = sqrt(px * px + py * py);
            double ang = atan2(px, -py) / D2R, diff;
            int k;
            if (ang < 0) ang += 360;
            if (d > R + q->ch * 0.3) continue;
            diff = fmod(q->rdSweep - ang + 360.0, 360.0);
            if (diff < 45) {
                double f = 1 - diff / 45;
                Put(q, x + i, y + j, f > 0.85 ? '#' : f > 0.55 ? '*' : f > 0.25 ? ':' : '.', f > 0.85 ? A_BRIGHT : f > 0.25 ? A_NORM : A_DIM);
                continue;
            }
            for (k = 1; k <= 4; k++)
                if (fabs(d - R * k / 4) < q->ch * 0.32) { Put(q, x + i, y + j, '.', k == 4 ? A_NORM : A_DIM); break; }
            if (fabs(px) < q->cw * 0.5 || fabs(py) < q->ch * 0.5) Put(q, x + i, y + j, fabs(px) < q->cw * 0.5 ? ':' : '-', A_DIM);
        }
    Put(q, (int)cx, (int)cy, '+', A_BRIGHT);
    for (i = 0; i < 8; i++) {
        if (q->rdI[i] > 0.05) {
            double a = q->rdA[i] * D2R;
            int px = (int)(cx + sin(a) * R * q->rdR[i] / q->cw), py = (int)(cy - cos(a) * R * q->rdR[i] / q->ch);
            Put(q, px, py, q->rdI[i] > 0.6 ? '@' : q->rdI[i] > 0.3 ? 'o' : '.', q->rdI[i] > 0.6 ? A_BRIGHT : q->rdI[i] > 0.3 ? A_NORM : A_DIM);
            if (q->rdI[i] > 0.3) PutF(q, px + 2, py, A_NORM, "T%02d", q->rdId[i]);
            n++;
        }
    }
    PutF(q, x, y + hh - 1, A_NORM, "BRG %03d  RNG 40NM  CONTACTS %d", (int)q->rdSweep, n);
}

/* ------------------------------------------------------------------ access */
static const char *WORDS[] = { "AARDVARK","BLETCHLEY","CARNIVAL","DOMINO","ECHELON","FALCON","GAMBIT","HARLEQUIN",
    "ICARUS","JUBILEE","KINGFISH","LABYRINTH","MAYFAIR","NOCTURNE","OVERLORD","PERISCOPE","QUASAR","ROULETTE",
    "SOVEREIGN","TRAFALGAR","UMBRELLA","VELVET","WINDSOR","XYLOPHONE","YEOMAN","ZEPPELIN" };
#define NWORDS ((int)(sizeof WORDS / sizeof *WORDS))

static void UpdateAccess(Q *q, double sdt)
{
    q->acT += sdt;
    if (q->acStage == 0) {
        if (Rf(&q->rng) < sdt * 18) {
            _snprintf(q->acGuess, sizeof q->acGuess, "%s%d", WORDS[Ri(&q->rng, NWORDS)], Ri(&q->rng, 100));
            q->acGuess[15] = 0;
            q->acTries += 1 + Ri(&q->rng, 40);
        }
        if (q->acT > 6) { q->acStage = 1; q->acT = 0; q->acOk = Ri(&q->rng, 4) != 0; }
    } else if (q->acT > 3.5) {
        q->acStage = 0; q->acT = 0; q->acTries = 0; q->acUser = Ri(&q->rng, NBIRDS);
    }
}

static void DrawAccess(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int blink = fmod(q->t, 0.5) < 0.3, i;
    (void)w;
    PutF(q, x, y, A_NORM, "REMOTE HOST: %s.%s", CITIES[q->acUser % NCITY].name, q->host);
    PutF(q, x, y + 1, A_NORM, "login: %s", BIRDS[q->acUser]);
    if (q->acStage == 0) {
        PutF(q, x, y + 2, A_NORM, "MODE: DICTIONARY ATTACK  WORDS: 48,211");
        PutF(q, x, y + 4, A_BRIGHT, "TRYING: %-16s", q->acGuess);
        PutF(q, x, y + 5, A_NORM, "ATTEMPTS: %7d", q->acTries);
        Bar(q, x, y + 6, IMIN(ww, 40), q->acT / 6, A_NORM);
        for (i = 0; i < hh - 8; i++) {
            unsigned hsh = Hash3(q->acTries / 7 + i, i, 77);
            PutF(q, x, y + 8 + i, A_DIM, "Password: %-14s Login incorrect", WORDS[hsh % NWORDS]);
        }
    } else {
        const char *msg = q->acOk ? (ww >= BannerW("ACCESS GRANTED", 0) ? "ACCESS GRANTED" : "GRANTED")
                                  : (ww >= BannerW("ACCESS DENIED", 0) ? "ACCESS DENIED" : "DENIED");
        int bw = BannerW(msg, 0), bx = x + (ww - bw) / 2, by = y + IMAX(3, (hh - 5) / 2 - 1);
        if (blink || q->acT > 1.5) Banner(q, bx, by, q->acOk ? A_BRIGHT : A_NORM, msg, 0);
        if (by + 6 < y + hh) PutF(q, x + (ww - 34) / 2, by + 6, q->acOk ? A_REV : A_NORM,
                                  q->acOk ? " USER %-11s LEVEL: OMEGA " : " LOCKOUT %-8s TRACE STARTED ", BIRDS[q->acUser]);
    }
}

/* ------------------------------------------------------------ mission clock */
static const char *OPS[] = { "NIGHTFALL", "THUNDERHEAD", "GOLDEN GATE", "SILVER FOX", "BLACK TIDE", "IRON CURTAIN", "WHITE KNIGHT", "RED HERRING" };
static void UpdateClock(Q *q, double sdt)
{
    q->ckLeft -= sdt;
    if (q->ckLeft < -4) {
        q->ckOp = Ri(&q->rng, 8);
        q->ckLeft = Ri(&q->rng, 3) == 0 ? 40 + Rf(&q->rng) * 30 : 180 + Rf(&q->rng) * 420;
    }
}

static void DrawClock(Q *q, Win *w, int x, int y, int ww, int hh)
{
    char b[16];
    double left = q->ckLeft;
    int s = left > 0 ? (int)left : 0, wide, bw, bx, by, i;
    int blink = fmod(q->t, 0.5) < 0.3, crit = left < 30;
    static const char *ms[] = { "INSERTION", "RENDEZVOUS", "PAYLOAD SWAP", "EXTRACTION", "EXFIL WINDOW" };
    (void)w;
    if (left > 0) _snprintf(b, sizeof b, "%02d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    else _snprintf(b, sizeof b, "00:00:00");
    b[15] = 0;
    wide = ww >= BannerW(b, 1) + 2;
    bw = BannerW(b, wide);
    bx = x + (ww - bw) / 2;
    by = y + 2;
    PutF(q, x, y, A_NORM, "OPERATION %s", OPS[q->ckOp]);
    PutF(q, x + ww - 12, y, crit && blink ? A_REV : A_DIM, crit ? " CRITICAL " : "T-MINUS   ");
    if (left > 0 || blink) Banner(q, bx, by, crit ? A_BRIGHT : A_NORM, b, wide);
    if (left <= 0 && by + 6 < y + hh) PutS(q, x + (ww - 30) / 2, by + 6, A_REV, "  WINDOW CLOSED - STAND DOWN  ");
    for (i = 0; i < 5 && by + 7 + i < y + hh; i++) {
        double at = (4 - i) * 60.0 + 20;
        int done = left < at;
        PutF(q, x + 2, by + 7 + i, done ? A_NORM : A_DIM, "T-%02d:%02d  %-14s %s", (int)at / 60, (int)at % 60, ms[i], done ? "[ DONE ]" : "[      ]");
    }
}
