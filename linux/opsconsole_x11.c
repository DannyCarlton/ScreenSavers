/*
 * Ops Console for Linux (X11). The panel code is ops-console/ unchanged; linux/gdilinux.h draws its
 * GDI calls with cairo and linux/xhost.h handles the window. Build with "make linux".
 */
#define LINUXGDI
#include "../ops-console/opsconsole.c"
#include "xhost.h"

static const char *SAVER_USAGE =
    "  -theme NAME       blue (default), green, amber or red\n"
    "  -speed NAME       slow, normal (default) or fast\n"
    "  -primary-only     panels on the primary monitor only; other monitors stay dark\n";

static Dash *g_x[MAXDASH];
static int g_nx;
static cairo_surface_t *g_surf;

static int Saver_Option(int argc, char **argv, int i)
{
    static const char *themes[] = { "blue", "green", "amber", "red" };
    static const char *speeds[] = { "slow", "normal", "fast" };
    const char *a = argv[i];
    int v;
    if (a[0] == '-' && a[1] == '-') a++;
    if (!strcmp(a, "-theme") && i + 1 < argc) {
        if ((v = hx_pick(argv[i + 1], themes, 4)) >= 0) g_theme = v;
        else fprintf(stderr, "opsconsole: unknown theme %s\n", argv[i + 1]);
        return 2;
    }
    if (!strcmp(a, "-speed") && i + 1 < argc) {
        if ((v = hx_pick(argv[i + 1], speeds, 3)) >= 0) g_speedIdx = v;
        else fprintf(stderr, "opsconsole: unknown speed %s\n", argv[i + 1]);
        return 2;
    }
    if (!strcmp(a, "-primary-only")) { g_allMon = 0; return 1; }
    if (!strcmp(a, "-all-monitors")) { g_allMon = 1; return 1; }
    return 0;
}

static void Saver_Setup(const HostMon *mon, int n, int w, int h, int mini)
{
    unsigned seed = (unsigned)time(NULL) * 2654435761u ^ (unsigned)getpid() * 40503u;
    int i;
    (void)w; (void)h;
    for (i = 0; i < n && g_nx < MAXDASH; i++) {
        RECT r;
        Dash *d = (Dash *)calloc(1, sizeof(Dash));
        if (!d) continue;
        SetRect(&r, mon[i].x, mon[i].y, mon[i].x + mon[i].w, mon[i].y + mon[i].h);
        DashInit(d, r, mini, seed + (unsigned)mon[i].idx * 40503u, NULL);
        d->active = g_allMon || mon[i].idx == 0;
        if (d->active) {
            /* the same panel groups per monitor as on Windows, so no panel shows twice */
            if (g_allMon) SetPool(d, mon[i].idx, mon[i].count);
            else SetPool(d, 0, 1);
            DashStart(d);
        }
        g_x[g_nx++] = d;
    }
}

static void Saver_Free(void)
{
    int i;
    for (i = 0; i < g_nx; i++) free(g_x[i]);
    g_nx = 0;
}

static void Saver_Frame(double dt, cairo_surface_t *img)
{
    int i;
    if (img != g_surf) {
        cairo_t *c = cairo_create(img);
        cairo_set_source_rgb(c, GetRValue(TH.bg) / 255.0, GetGValue(TH.bg) / 255.0, GetBValue(TH.bg) / 255.0);
        cairo_paint(c);
        cairo_destroy(c);
        gl_Begin(img);
        g_surf = img;
    }
    for (i = 0; i < g_nx; i++) {
        DashUpdate(g_x[i], dt);
        DashRender(NULL, g_x[i]);
    }
    gl_EndFrame();
}

int main(int argc, char **argv)
{
    int i;
    for (i = 1; i < argc; i++) Saver_Option(argc, argv, i); /* theme first: InitTheme builds the pens */
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
    InitTheme();
    return HostRun(argc, argv, "Ops Console");
}
