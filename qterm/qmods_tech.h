/* Technical branch panels: gadget wireframe, voiceprint scope, telemetry, frequency scanner, octal dump, workshop queue */

/* ------------------------------------------------------------- gadget models */
#define GSEG 480
typedef struct { float a[3], b[3]; } Seg;
static Seg g_mdl[4][GSEG];
static int g_mdlN[4], g_mdlInit;
static float g_call[4][3][3];
static const char *GNAME[4] = { "WRIST CHRONOGRAPH MK VII", "FOUNTAIN PEN MODEL 4", "ATTACHE CASE TYPE 9", "SURVEILLANCE SATELLITE" };
static const char *GPART[4][3] = {
    { "LASER CUTTER 0.4 MW", "GRAPPLE LINE 30 M", "SIGNAL BEACON 90 KM" },
    { "3-CLICK ARMING", "TRANSMITTER 2 KM", "TRANQUILIZER DART" },
    { "FALSE BOTTOM", "RF TRANSMITTER", "SELF-DESTRUCT" },
    { "SOLAR ARRAY 4.2 KW", "UPLINK DISH", "THRUSTER PACK" } };

static void AddSeg(int m, double x0, double y0, double z0, double x1, double y1, double z1)
{
    Seg *s;
    if (g_mdlN[m] >= GSEG) return;
    s = &g_mdl[m][g_mdlN[m]++];
    s->a[0] = (float)x0; s->a[1] = (float)y0; s->a[2] = (float)z0;
    s->b[0] = (float)x1; s->b[1] = (float)y1; s->b[2] = (float)z1;
}

/* axis: 0 circle in YZ plane, 1 in XZ plane, 2 in XY plane */
static void AddCircle(int m, double cx, double cy, double cz, double r, int axis, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        double a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n;
        double p0[3] = { cx, cy, cz }, p1[3] = { cx, cy, cz };
        int u = axis == 0 ? 1 : 0, v = axis == 2 ? 1 : 2;
        p0[u] += cos(a0) * r; p0[v] += sin(a0) * r;
        p1[u] += cos(a1) * r; p1[v] += sin(a1) * r;
        AddSeg(m, p0[0], p0[1], p0[2], p1[0], p1[1], p1[2]);
    }
}

static void AddBox(int m, double x0, double y0, double z0, double x1, double y1, double z1)
{
    AddSeg(m, x0, y0, z0, x1, y0, z0); AddSeg(m, x1, y0, z0, x1, y1, z0); AddSeg(m, x1, y1, z0, x0, y1, z0); AddSeg(m, x0, y1, z0, x0, y0, z0);
    AddSeg(m, x0, y0, z1, x1, y0, z1); AddSeg(m, x1, y0, z1, x1, y1, z1); AddSeg(m, x1, y1, z1, x0, y1, z1); AddSeg(m, x0, y1, z1, x0, y0, z1);
    AddSeg(m, x0, y0, z0, x0, y0, z1); AddSeg(m, x1, y0, z0, x1, y0, z1); AddSeg(m, x1, y1, z0, x1, y1, z1); AddSeg(m, x0, y1, z0, x0, y1, z1);
}

static void SetCall(int m, int k, double x, double y, double z) { g_call[m][k][0] = (float)x; g_call[m][k][1] = (float)y; g_call[m][k][2] = (float)z; }

static void BuildModels(void)
{
    int i;
    /* 0: wristwatch */
    AddCircle(0, 0, 0, 0.18, 1.0, 2, 28); AddCircle(0, 0, 0, -0.18, 1.0, 2, 28); AddCircle(0, 0, 0, 0.2, 0.82, 2, 28);
    for (i = 0; i < 8; i++) { double a = i * PI / 4; AddSeg(0, cos(a), sin(a), 0.18, cos(a), sin(a), -0.18); }
    for (i = 0; i < 12; i++) { double a = i * PI / 6; AddSeg(0, cos(a) * 0.68, sin(a) * 0.68, 0.2, cos(a) * 0.8, sin(a) * 0.8, 0.2); }
    AddSeg(0, 0, 0, 0.2, 0.1, 0.55, 0.2); AddSeg(0, 0, 0, 0.2, 0.42, -0.12, 0.2);
    AddBox(0, -0.45, 0.95, -0.1, 0.45, 2.1, 0.1); AddBox(0, -0.45, -2.1, -0.1, 0.45, -0.95, 0.1);
    for (i = 1; i < 4; i++) { AddSeg(0, -0.45, 0.95 + i * 0.28, 0.1, 0.45, 0.95 + i * 0.28, 0.1); AddSeg(0, -0.45, -0.95 - i * 0.28, 0.1, 0.45, -0.95 - i * 0.28, 0.1); }
    AddBox(0, 1.0, -0.12, -0.1, 1.25, 0.12, 0.1);
    SetCall(0, 0, 1.25, 0, 0); SetCall(0, 1, 0, 0, 0.2); SetCall(0, 2, 0, -2.1, 0);
    /* 1: pen */
    AddCircle(1, -1.7, 0, 0, 0.16, 0, 14); AddCircle(1, -0.5, 0, 0, 0.16, 0, 14); AddCircle(1, 1.0, 0, 0, 0.14, 0, 14);
    for (i = 0; i < 6; i++) {
        double a = i * PI / 3;
        AddSeg(1, -1.7, cos(a) * 0.16, sin(a) * 0.16, -0.5, cos(a) * 0.16, sin(a) * 0.16);
        AddSeg(1, -0.5, cos(a) * 0.15, sin(a) * 0.15, 1.0, cos(a) * 0.14, sin(a) * 0.14);
        AddSeg(1, 1.0, cos(a) * 0.14, sin(a) * 0.14, 1.7, 0, 0);
    }
    AddSeg(1, -1.55, 0.16, 0, -1.55, 0.3, 0); AddSeg(1, -1.55, 0.3, 0, -0.6, 0.3, 0); AddSeg(1, -0.6, 0.3, 0, -0.6, 0.2, 0);
    AddCircle(1, -1.85, 0, 0, 0.08, 0, 10); AddSeg(1, -1.7, 0, 0, -1.85, 0, 0);
    SetCall(1, 0, -1.85, 0, 0); SetCall(1, 1, -0.5, 0.16, 0); SetCall(1, 2, 1.7, 0, 0);
    /* 2: attache case */
    AddBox(2, -1.5, -0.95, -0.3, 1.5, 0.95, 0.3); AddSeg(2, -1.5, -0.95, 0, 1.5, -0.95, 0); AddSeg(2, 1.5, -0.95, 0, 1.5, 0.95, 0);
    AddSeg(2, -1.5, 0.95, 0, 1.5, 0.95, 0); AddSeg(2, -1.5, -0.95, 0, -1.5, 0.95, 0);
    for (i = 0; i < 10; i++) {
        double a0 = PI * i / 10, a1 = PI * (i + 1) / 10;
        AddSeg(2, -0.45 * cos(a0), 0.95 + 0.38 * sin(a0), 0, -0.45 * cos(a1), 0.95 + 0.38 * sin(a1), 0);
    }
    AddBox(2, -1.05, 0.85, 0.28, -0.75, 0.95, 0.36); AddBox(2, 0.75, 0.85, 0.28, 1.05, 0.95, 0.36);
    AddBox(2, -1.3, -0.8, -0.28, 1.3, -0.45, -0.05);
    SetCall(2, 0, 0, -0.62, -0.28); SetCall(2, 1, -0.9, 0.95, 0.36); SetCall(2, 2, 0.9, 0.95, 0.36);
    /* 3: satellite */
    AddBox(3, -0.5, -0.5, -0.5, 0.5, 0.5, 0.5);
    for (i = 0; i < 2; i++) {
        double s = i ? 1 : -1;
        int k;
        AddSeg(3, s * 0.5, 0, 0, s * 0.7, 0, 0);
        AddBox(3, s * 0.7, -0.02, -0.4, s * 2.4, 0.02, 0.4);
        for (k = 1; k < 5; k++) AddSeg(3, s * (0.7 + k * 0.34), 0.02, -0.4, s * (0.7 + k * 0.34), 0.02, 0.4);
    }
    AddCircle(3, 0, 1.0, 0, 0.55, 1, 20);
    for (i = 0; i < 4; i++) { double a = i * PI / 2; AddSeg(3, cos(a) * 0.55, 1.0, sin(a) * 0.55, 0, 1.45, 0); }
    AddSeg(3, 0, 0.5, 0, 0, 1.0, 0); AddSeg(3, 0, -0.5, 0, 0, -0.9, 0); AddCircle(3, 0, -0.9, 0, 0.18, 1, 10);
    SetCall(3, 0, 2.4, 0, 0.4); SetCall(3, 1, 0, 1.45, 0); SetCall(3, 2, 0, -0.9, 0);
    g_mdlInit = 1;
}

static void UpdateGadget(Q *q, double sdt)
{
    q->gdRot += sdt * 0.55;
    q->gdT += sdt;
    if (q->gdT > 16) { q->gdT = 0; q->gdModel = (q->gdModel + 1 + Ri(&q->rng, 3)) % 4; }
}

typedef struct { double W, H, S, cr, sr, ct, st; int sx, sy; } GProj;
static int GPt(const GProj *g, const float *p, int *bx, int *by)
{
    double x1 = p[0] * g->cr + p[2] * g->sr, z1 = -p[0] * g->sr + p[2] * g->cr;
    double y2 = p[1] * g->ct - z1 * g->st, z2 = p[1] * g->st + z1 * g->ct, f = 4.5 / (4.5 + z2);
    *bx = (int)((g->W / 2 + x1 * f * g->S) / g->sx);
    *by = (int)((g->H / 2 - y2 * f * g->S) / g->sy);
    return z2 < 0;
}

static void DrawGadget(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int m = q->gdModel, i, tx, ty, tw;
    GProj g;
    double load = IMIN(1.0, q->gdT / 1.5);
    int scanY;
    if (!g_mdlInit) BuildModels();
    if (w->hb) {
        HDecay(w, 0.55);
        g.sx = w->hsx; g.sy = w->hsy;
        g.W = w->hbw * g.sx; g.H = w->hbh * g.sy;
        g.S = IMIN(g.W, g.H) * 0.23;
        g.cr = cos(q->gdRot); g.sr = sin(q->gdRot); g.ct = cos(0.42); g.st = sin(0.42);
        scanY = (int)(load * w->hbh);
        /* turntable */
        for (i = 0; i < 36; i++) {
            float a[3], b[3];
            int x0, y0, x1, y1;
            a[0] = (float)(cos(i * PI / 18) * 2.3); a[1] = -1.6f; a[2] = (float)(sin(i * PI / 18) * 2.3);
            b[0] = (float)(cos((i + 1) * PI / 18) * 2.3); b[1] = -1.6f; b[2] = (float)(sin((i + 1) * PI / 18) * 2.3);
            GPt(&g, a, &x0, &y0); GPt(&g, b, &x1, &y1);
            HDotLine(w, x0, y0, x1, y1, 110);
        }
        for (i = 0; i < g_mdlN[m]; i++) {
            int x0, y0, x1, y1, f0 = GPt(&g, g_mdl[m][i].a, &x0, &y0), f1 = GPt(&g, g_mdl[m][i].b, &x1, &y1);
            if (load < 1 && (y0 > scanY || y1 > scanY)) continue;
            HLine(w, x0, y0, x1, y1, f0 || f1 ? 255 : 150);
        }
        if (load < 1) HLine(w, 0, scanY, w->hbw - 1, scanY, 255);
        else
            for (i = 0; i < 3; i++) {
                int px, py, lx, ly;
                char lb[2];
                GPt(&g, g_call[m][i], &px, &py);
                lx = px + (i == 1 ? -14 : 12); ly = py - 10 - i * 3;
                HLine(w, px - 2, py - 2, px + 2, py - 2, 255); HLine(w, px - 2, py + 2, px + 2, py + 2, 255);
                HLine(w, px - 2, py - 2, px - 2, py + 2, 255); HLine(w, px + 2, py - 2, px + 2, py + 2, 255);
                HDotLine(w, px, py, lx + 1, ly + 6, 200);
                lb[0] = (char)('A' + i); lb[1] = 0;
                HText(w, lx, ly, lb, 255);
            }
        HText(w, 2, 2, load < 1 ? "LOADING" : "ROT", 200);
    }
    /* text side */
    if (w->hw > 0 && w->hw < ww) { tx = x + w->hw + 1; ty = y; tw = ww - w->hw - 1; }
    else { tx = x; ty = y + (w->hw ? w->hh : 0); tw = ww; }
    (void)hh;
    PutS(q, tx, ty, A_BRIGHT, GNAME[m]);
    PutF(q, tx, ty + 1, A_DIM, "PROTOTYPE Q-%03d  REV %c", 100 + m * 37, 'C' + m);
    for (i = 0; i < 3; i++) PutF(q, tx, ty + 2 + i, A_NORM, "%c  %s", 'A' + i, GPART[m][i]);
    if (ty + 5 < y + hh) {
        PutS(q, tx, ty + 5, A_NORM, "STATUS ");
        PutS(q, tx + 7, ty + 5, fmod(q->t, 1.0) < 0.6 ? A_REV : A_NORM, load < 1 ? " LOADING  " : " FIELD TEST ");
    }
    {
        static const char *spec[4][3] = { { "MASS 0.21 KG", "CELL 6 HRS", "DEPTH 300 M" }, { "MASS 0.04 KG", "RANGE 2 KM", "ARMING 3 CLICKS" },
                                          { "MASS 4.8 KG", "LOCK 3-WHEEL", "FUSE 8 SEC" }, { "MASS 840 KG", "ORBIT GEO", "LIFE 7 YRS" } };
        static const char *tests[6] = { "POWER-ON SELF TEST", "ACTUATOR CYCLE", "RF LINK CHECK", "THERMAL SOAK", "DROP TEST 2 M", "FIELD DISGUISE" };
        int ry = ty + 7, k2;
        for (k2 = 0; k2 < 3 && ry < y + hh; k2++, ry++) PutS(q, tx, ry, A_DIM, spec[m][k2]);
        ry++;
        if (ry < y + hh) { PutS(q, tx, ry, A_NORM, "TEST SEQUENCE"); ry++; }
        for (k2 = 0; k2 < 6 && ry < y + hh; k2++, ry++) {
            double at = 2 + k2 * 2.0;
            int st = q->gdT > at + 1.5 ? 2 : q->gdT > at ? 1 : 0;
            PutF(q, tx, ry, st ? A_NORM : A_DIM, "%-20s", tests[k2]);
            PutS(q, tx + 21, ry, st == 2 ? A_BRIGHT : st == 1 ? (fmod(q->t, 0.4) < 0.25 ? A_REV : A_NORM) : A_DIM,
                 st == 2 ? (((m + k2) % 7 == 3) ? "[FAIL]" : "[PASS]") : st == 1 ? "[....]" : "[    ]");
        }
    }
    (void)tw;
}

/* ------------------------------------------------------------------ scope */
static void UpdateScope(Q *q, double sdt)
{
    q->scAcc += sdt * 160;
    while (q->scAcc >= 1) {
        double env, v;
        q->scAcc -= 1;
        q->scPh[0] += 4.2 / 160;
        q->scPh[1] += 2 * PI * 23 / 160;
        q->scPh[2] += 2 * PI * 61 / 160;
        env = sin(q->scPh[0] * PI);
        env = env > 0 ? pow(env, 1.4) : 0;
        if (fmod(q->scPh[0], 9.0) > 6.5) env *= 0.05;
        v = env * (0.6 * sin(q->scPh[1]) + 0.3 * sin(q->scPh[2]) + 0.25 * (Rf(&q->rng) - 0.5));
        q->scTrace[q->scI] = (float)v;
        q->scI = (q->scI + 1) % ECGN;
    }
    q->scMatch += ((88 + Rf(&q->rng) * 11) - q->scMatch) * sdt * 0.3;
}

static void DrawScope(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int i, ty;
    if (w->hb) {
        int H = w->hbh, W = w->hbw, cy = H / 2, px = 0, py = cy;
        HDecay(w, 0.30);
        for (i = 1; i < 10; i++) HDotLine(w, i * W / 10, 0, i * W / 10, H - 1, 70);
        for (i = 1; i < 4; i++) HDotLine(w, 0, i * H / 4, W - 1, i * H / 4, 70);
        for (i = 0; i < W; i++) {
            int idx = (q->scI + (int)((double)i / W * ECGN)) % ECGN;
            int yy = cy - (int)(q->scTrace[idx] * H * 0.42);
            if (i) HLine(w, px, py, i, yy, 255);
            px = i; py = yy;
        }
        HText(w, 2, 2, "CH1 50MV", 160);
    }
    ty = y + (w->hw ? w->hh : 0);
    PutF(q, x, ty, A_NORM, "SUBJECT: %s   SAMPLE %04d", BIRDS[(int)(q->t / 20) % NBIRDS], (int)(q->t * 3) % 10000);
    PutS(q, x, ty + 1, A_NORM, "MATCH ");
    Bar(q, x + 6, ty + 1, IMIN(24, ww - 16), q->scMatch / 100, A_BRIGHT);
    PutF(q, x + 7 + IMIN(24, ww - 16), ty + 1, A_BRIGHT, "%5.1f%%", q->scMatch);
    PutF(q, x, ty + 2, A_DIM, "F1 %3d  F2 %4d  F3 %4d HZ", 480 + Ri(&q->rng, 60), 1500 + Ri(&q->rng, 200), 2400 + Ri(&q->rng, 300));
    (void)hh;
}

/* -------------------------------------------------------------- telemetry */
static void UpdateTelem(Q *q, double sdt)
{
    unsigned *r = &q->rng;
    q->tmSpeed += ((70 + 120 * (0.5 + 0.5 * sin(q->t * 0.13)) + 60 * sin(q->t * 0.47) * sin(q->t * 0.11) + (Rf(r) - 0.5) * 60) - q->tmSpeed) * sdt * 0.9;
    q->tmRpm = 1500 + q->tmSpeed * 22 + (Rf(r) - 0.5) * 300;
    q->tmFuel -= sdt * 0.002;
    if (q->tmFuel < 0.08) q->tmFuel = 0.95;
    q->tmTemp += ((88 + q->tmSpeed / 12) - q->tmTemp) * sdt * 0.1;
    q->tmBoost = CLAMP01(q->tmBoost + (Rf(r) - 0.5) * sdt * 2);
    q->tmAcc += sdt * 4;
    while (q->tmAcc >= 1) { q->tmAcc -= 1; q->tmHist[q->tmHi] = q->tmSpeed; q->tmHi = (q->tmHi + 1) % 128; }
    if (Rf(r) < sdt * 0.12) q->tmCm[Ri(r, 4)] ^= 1;
}

static void DrawTelem(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int bw = ww - 22, i, j, gh;
    static const char *cmn[4] = { "SMOKE", "OIL SLICK", "RADAR JAM", "ARMOR" };
    (void)w;
    PutS(q, x, y, A_BRIGHT, "VEHICLE: GT INTERCEPTOR // UNIT 4");
    PutS(q, x, y + 1, A_NORM, "SPEED"); Bar(q, x + 8, y + 1, bw, q->tmSpeed / 320, A_BRIGHT); PutF(q, x + 9 + bw, y + 1, A_BRIGHT, "%4.0f KM/H", q->tmSpeed);
    PutS(q, x, y + 2, A_NORM, "RPM");   Bar(q, x + 8, y + 2, bw, q->tmRpm / 8000, q->tmRpm > 6800 ? A_BRIGHT : A_NORM); PutF(q, x + 9 + bw, y + 2, A_NORM, "%5.0f", q->tmRpm);
    PutS(q, x, y + 3, A_NORM, "FUEL");  Bar(q, x + 8, y + 3, bw, q->tmFuel, A_NORM); PutF(q, x + 9 + bw, y + 3, A_NORM, "%4.0f %%", q->tmFuel * 100);
    PutS(q, x, y + 4, A_NORM, "OIL C"); Bar(q, x + 8, y + 4, bw, (q->tmTemp - 40) / 100, A_NORM); PutF(q, x + 9 + bw, y + 4, A_NORM, "%4.0f", q->tmTemp);
    PutS(q, x, y + 5, A_NORM, "BOOST"); Bar(q, x + 8, y + 5, bw, q->tmBoost, A_NORM); PutF(q, x + 9 + bw, y + 5, A_NORM, "%4.2f BAR", q->tmBoost * 1.4);
    gh = hh - 9;
    if (gh >= 3) {
        int gw = IMIN(ww - 6, 128);
        PutS(q, x, y + 7, A_DIM, "320");
        PutS(q, x, y + 7 + gh - 1, A_DIM, "  0");
        for (i = 0; i < gw; i++) {
            double v = q->tmHist[(q->tmHi - gw + i + 256) % 128] / 320.0 * gh * 2;
            int full = (int)v / 2, half = (int)v % 2;
            for (j = 0; j < gh; j++) {
                int row = y + 7 + gh - 1 - j;
                if (j < full) Put(q, x + 4 + i, row, B_FULL, j > gh * 0.8 ? A_BRIGHT : A_NORM);
                else if (j == full && half) Put(q, x + 4 + i, row, B_LO, A_NORM);
                else if (j % 2 == 0 && i % 4 == 0) Put(q, x + 4 + i, row, '.', A_DIM);
            }
        }
    }
    {
        int cx = x, k;
        for (k = 0; k < 4 && cx < x + ww - 8; k++) {
            cx += PutF(q, cx, y + hh - 1, A_NORM, "%s", cmn[k]) + 1;
            cx += PutF(q, cx, y + hh - 1, q->tmCm[k] ? A_REV : A_DIM, q->tmCm[k] ? "ARMED" : "SAFE ") + 2;
        }
    }
}

/* ------------------------------------------------------------- freq scan */
static void UpdateFreq(Q *q, double sdt)
{
    int i;
    for (i = 0; i < 64; i++) {
        double f = i / 64.0, v = 0.08 + Rf(&q->rng) * 0.2;
        v += 0.8 * exp(-pow((f - (0.3 + 0.1 * sin(q->t * 0.2))) / 0.03, 2));
        v += 0.6 * exp(-pow((f - 0.72) / 0.02, 2)) * (0.6 + 0.4 * sin(q->t * 2));
        v += 0.4 * exp(-pow((f - (0.5 + 0.3 * sin(q->t * 0.07))) / 0.015, 2));
        q->fqBars[i] += (v - q->fqBars[i]) * IMIN(1.0, sdt * 8);
        q->fqPeak[i] -= sdt * 0.25;
        if (q->fqPeak[i] < q->fqBars[i]) q->fqPeak[i] = q->fqBars[i];
    }
    if (q->fqLockT > 0) q->fqLockT -= sdt;
    else {
        q->fqScan += sdt * 0.12;
        if (q->fqScan >= 1) q->fqScan -= 1;
        if (q->fqBars[(int)(q->fqScan * 64) % 64] > 0.75) { q->fqLockT = 2.5; q->fqLock = (int)(q->fqScan * 64) % 64; }
    }
}

static void DrawFreq(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int gh = hh - 4, n = IMIN(64, ww), i, j, cur = (int)(q->fqScan * n);
    double mhz = 118 + q->fqScan * 60;
    (void)w;
    if (gh < 3) return;
    for (i = 0; i < n; i++) {
        int bi = i * 64 / n;
        double v = q->fqBars[bi] * gh * 2;
        int full = (int)v / 2, half = (int)v % 2, pk = (int)(q->fqPeak[bi] * gh);
        for (j = 0; j < gh; j++) {
            int row = y + 1 + gh - 1 - j;
            if (j < full) Put(q, x + i, row, B_FULL, j > gh * 0.75 ? A_BRIGHT : A_NORM);
            else if (j == full && half) Put(q, x + i, row, B_LO, A_NORM);
            else if (j == pk) Put(q, x + i, row, B_UP, A_DIM);
        }
    }
    Put(q, x + cur, y, 0x25BC, A_BRIGHT);
    Fill(q, x, y + gh + 1, n, C_H, A_DIM);
    PutF(q, x, y + gh + 2, A_DIM, "118.000");
    PutF(q, x + n - 7, y + gh + 2, A_DIM, "178.000");
    if (q->fqLockT > 0) PutF(q, x, y + hh - 1, fmod(q->t, 0.5) < 0.3 ? A_REV : A_BRIGHT, " *** CARRIER LOCKED %7.3f MHZ *** ", 118 + q->fqLock * 60.0 / 64);
    else PutF(q, x, y + hh - 1, A_NORM, "SCANNING %7.3f MHZ  STEP 12.5 KHZ", mhz);
}

/* ------------------------------------------------------------- octal dump */
static void UpdateOctal(Q *q, double sdt)
{
    int i, n = (int)(sdt * 50) + 1;
    for (i = 0; i < n; i++) { int k = Ri(&q->rng, 512); q->ocB[k] = (unsigned char)Ri(&q->rng, 256); q->ocAge[k] = 255; }
    for (i = 0; i < 512; i++) { int a = q->ocAge[i] - (int)(sdt * 300) - 1; q->ocAge[i] = (unsigned char)(a < 0 ? 0 : a); }
    q->ocShift += sdt;
    if (q->ocShift > 1.2) {
        q->ocShift = 0;
        memmove(q->ocB, q->ocB + 16, 512 - 16);
        memmove(q->ocAge, q->ocAge + 16, 512 - 16);
        for (i = 512 - 16; i < 512; i++) { q->ocB[i] = (unsigned char)Ri(&q->rng, 256); q->ocAge[i] = 140; }
        q->ocAddr += 16;
    }
}

static void DrawOctal(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int words = IMIN(8, (ww - 9) / 7), r, k;
    (void)w;
    if (words < 1) return;
    for (r = 0; r < hh && (r + 1) * 16 <= 512; r++) {
        PutF(q, x, y + r, A_DIM, "%07o", (q->ocAddr + r * 16) & 0x1FFFFF);
        for (k = 0; k < words; k++) {
            int i = r * 16 + k * 2, age = IMAX(q->ocAge[i], q->ocAge[i + 1]);
            PutF(q, x + 9 + k * 7, y + r, age > 120 ? A_BRIGHT : A_NORM, "%06o", q->ocB[i] | (q->ocB[i + 1] << 8));
        }
    }
}

/* -------------------------------------------------------- workshop queue */
static const char *PROJ[] = { "MAGNETIC WRISTWATCH", "RECOIL GRAPPLE BELT", "SIGNET RING CAMERA", "X-RAY SPECTACLES",
    "SONIC CUFFLINKS", "ROCKET BELT MK III", "AMPHIBIOUS SALOON", "UMBRELLA GAS GUN", "HOMING SHOE HEEL",
    "CIGARETTE CASE LASER", "RADIO HEARING AID", "FLARE PEN", "PITON PISTOL", "PARACHUTE BRIEFCASE", "LOCKPICK LIGHTER" };
#define NPROJ ((int)(sizeof PROJ / sizeof *PROJ))
static const char *PSTAT[] = { "DESIGN", "FABRICATE", "TESTING", "FIELD READY", "FAILED" };
static const char *ENG[] = { "R.HOLT", "M.ASHE", "D.PRYCE", "T.VANCE", "J.OKAFOR", "S.LINDQVIST", "P.MARSH", "E.CORRIGAN", "H.BRAND", "A.KOVAC" };

static void NewProj(Q *q, int i)
{
    q->pjName[i] = Ri(&q->rng, NPROJ);
    q->pjVal[i] = 0;
    q->pjRate[i] = 0.01 + Rf(&q->rng) * 0.04;
    q->pjStat[i] = 0;
}

static void UpdateProj(Q *q, double sdt)
{
    int i;
    for (i = 0; i < 10; i++) {
        if (q->pjStat[i] >= 3) {
            q->pjVal[i] += sdt * 0.1;
            if (q->pjVal[i] > 1.5) NewProj(q, i);
            continue;
        }
        q->pjVal[i] += q->pjRate[i] * sdt;
        q->pjStat[i] = q->pjVal[i] < 0.3 ? 0 : q->pjVal[i] < 0.65 ? 1 : 2;
        if (q->pjVal[i] >= 1) { q->pjStat[i] = Ri(&q->rng, 5) == 0 ? 4 : 3; q->pjVal[i] = 1; }
    }
}

static void DrawProj(Q *q, Win *w, int x, int y, int ww, int hh)
{
    int i, showEng = ww >= 66, bw;
    (void)w;
    bw = ww - 28 - (showEng ? 12 : 0) - 12;
    if (bw < 4) bw = 0;
    Fill(q, x, y, ww, ' ', A_REV);
    PutS(q, x, y, A_REV, " PROJ  DESCRIPTION");
    if (showEng) PutS(q, x + 28, y, A_REV, "ENGINEER");
    if (bw >= 8) PutS(q, x + 28 + (showEng ? 12 : 0), y, A_REV, "PROGRESS");
    PutS(q, x + ww - 11, y, A_REV, "STATUS");
    for (i = 0; i < 10 && i < hh - 1; i++) {
        int row = y + 1 + i, st = q->pjStat[i], cx = x + 28;
        PutF(q, x, row, A_DIM, " Q-%03d", 100 + (q->pjName[i] * 13 + i * 7) % 900);
        PutF(q, x + 7, row, A_NORM, "%-20.20s", PROJ[q->pjName[i]]);
        if (showEng) { PutF(q, cx, row, A_DIM, "%-11s", ENG[(q->pjName[i] + i) % 10]); cx += 12; }
        if (bw >= 8) Bar(q, cx, row, bw, IMIN(1.0, q->pjVal[i]), A_NORM);
        else PutF(q, x + ww - 16, row, A_NORM, "%3d%%", (int)(IMIN(1.0, q->pjVal[i]) * 100));
        PutF(q, x + ww - 11, row, st == 4 ? (fmod(q->t, 0.6) < 0.35 ? A_REV : A_BRIGHT) : st == 3 ? A_BRIGHT : A_NORM, "%-11s", PSTAT[st]);
    }
}
