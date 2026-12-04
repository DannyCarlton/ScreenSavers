/*
 * QTerm Workstation for Linux (X11). The picture comes from qterm/ unchanged (software renderer and
 * phosphor); linux/xhost.h handles the window. Build with "make linux".
 */
#define LINUXGDI
#define Screen QScreen /* Xlib has its own "Screen" */
#include "../qterm/qterm.c"
#undef Screen
#include "xhost.h"

static const char *SAVER_USAGE =
    "  -tube NAME        green (default), amber, white, alternate (green / amber by monitor) or random\n"
    "  -speed NAME       slow, normal (default) or fast\n"
    "  -brightness N     100 (default), 75 or 50\n"
    "  -no-glow          no glow around the letters\n"
    "  -no-scanlines     no scan lines\n"
    "  -no-night-dim     stay at full brightness between 10 PM and 6 AM\n"
    "  -primary-only     panels on the primary monitor only; other monitors stay dark\n";

static QScreen *g_x[MAXDASH];
static int g_nx, g_xNight = -1;
static double g_xNightT;

static int Saver_Option(int argc, char **argv, int i)
{
    static const char *tubes[] = { "green", "amber", "white", "alternate", "random" };
    static const char *speeds[] = { "slow", "normal", "fast" };
    static const char *bright[] = { "100", "75", "50" };
    const char *a = argv[i];
    int v;
    if (a[0] == '-' && a[1] == '-') a++;
    if ((!strcmp(a, "-tube") || !strcmp(a, "-phosphor")) && i + 1 < argc) {
        if ((v = hx_pick(argv[i + 1], tubes, 5)) >= 0) g_phos = v;
        else fprintf(stderr, "qterm: unknown tube %s\n", argv[i + 1]);
        return 2;
    }
    if (!strcmp(a, "-speed") && i + 1 < argc) {
        if ((v = hx_pick(argv[i + 1], speeds, 3)) >= 0) g_speedIdx = v;
        else fprintf(stderr, "qterm: unknown speed %s\n", argv[i + 1]);
        return 2;
    }
    if (!strcmp(a, "-brightness") && i + 1 < argc) {
        const char *b = argv[i + 1];
        char t[8];
        snprintf(t, sizeof t, "%s", b);
        if (t[0] && t[strlen(t) - 1] == '%') t[strlen(t) - 1] = 0;
        if (!strcasecmp(t, "full")) v = 0;
        else v = hx_pick(t, bright, 3);
        if (v >= 0) g_bright = v;
        else fprintf(stderr, "qterm: brightness must be 100, 75 or 50\n");
        return 2;
    }
    if (!strcmp(a, "-no-glow")) { g_glow = 0; return 1; }
    if (!strcmp(a, "-no-scanlines")) { g_scan = 0; return 1; }
    if (!strcmp(a, "-no-night-dim")) { g_night = 0; return 1; }
    if (!strcmp(a, "-primary-only")) { g_allMon = 0; return 1; }
    if (!strcmp(a, "-all-monitors")) { g_allMon = 1; return 1; }
    return 0;
}

static void Saver_Setup(const HostMon *mon, int n, int w, int h, int mini)
{
    unsigned seed = (unsigned)time(NULL) * 2654435761u ^ (unsigned)getpid() * 40503u;
    /* XScreenSaver starts a separate copy per monitor; "random" must pick the same tube in all of them,
       so that choice comes from the current minute rather than from this copy's own seed */
    unsigned tubeSeed = (unsigned)(time(NULL) / 60) * 2654435761u;
    int i;
    (void)w; (void)h;
    for (i = 0; i < n && g_nx < MAXDASH; i++) {
        QScreen *s = ScreenNew(mon[i].x, mon[i].y, mon[i].w, mon[i].h, mini, seed + (unsigned)mon[i].idx * 40503u,
                              TubeFor(mon[i].idx, tubeSeed));
        if (!s) continue;
        s->d.active = g_allMon || mon[i].idx == 0;
        if (s->d.active) {
            if (g_allMon) SetPool(&s->d, mon[i].idx, mon[i].count);
            else SetPool(&s->d, 0, 1);
            DashStart(&s->d);
        }
        g_x[g_nx++] = s;
    }
    g_xNight = -1;
}

static void Saver_Free(void)
{
    int i;
    for (i = 0; i < g_nx; i++) {
        QScreen *s = g_x[i];
        free(s->p.drive); free(s->p.persist); free(s->p.t1); free(s->p.t2); free(s->p.row);
        free(s);
    }
    g_nx = 0;
}

/* dimmer between 10 PM and 6 AM local time */
static void XCheckNight(void)
{
    time_t t;
    struct tm lt;
    int night, i;
    if (!g_night) return;
    if (g_xNight >= 0 && hx_now() - g_xNightT < 30) return;
    g_xNightT = hx_now();
    t = time(NULL);
    localtime_r(&t, &lt);
    night = lt.tm_hour >= 22 || lt.tm_hour < 6;
    if (night == g_xNight) return;
    g_xNight = night;
    for (i = 0; i < g_nx; i++) ScreenNight(g_x[i], night);
}

static void Saver_Frame(double dt, cairo_surface_t *img)
{
    DWORD *bits;
    int pitch, i;
    XCheckNight();
    cairo_surface_flush(img);
    bits = (DWORD *)cairo_image_surface_get_data(img);
    pitch = cairo_image_surface_get_stride(img) / 4;
    for (i = 0; i < g_nx; i++) ScreenFrame(g_x[i], dt, bits, pitch);
    cairo_surface_mark_dirty(img);
}

int main(int argc, char **argv)
{
    g_speed = 1.0;
    {
        int i;
        for (i = 1; i < argc; i++) Saver_Option(argc, argv, i);
    }
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
    RetroTheme();
    return HostRun(argc, argv, "QTerm Workstation");
}
