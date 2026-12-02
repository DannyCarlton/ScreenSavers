/* Browser entry points for QTerm Workstation (compiled to docs/qterm.wasm). */
#define WEBGDI
#include "../qterm/qterm.c"

static Screen *g_web;
static DWORD *g_webBits;
static int g_webW, g_webH, g_webTheme = 1;

static void WebFree(void)
{
    if (!g_web) return;
    free(g_web->p.drive); free(g_web->p.persist); free(g_web->p.t1); free(g_web->p.t2); free(g_web->p.row);
    free(g_web);
    g_web = NULL;
}

/* group: -1 = all panels, 0 = operations, 1 = lab, 2 = engineering; theme: 0 green, 1 amber, 2 white */
__attribute__((export_name("init"))) void web_init(int w, int h, int group, int theme, int speed, unsigned seed)
{
    g_speedIdx = speed < 0 ? 0 : speed > 2 ? 2 : speed;
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
    if (g_webTheme) { RetroTheme(); g_webTheme = 0; }
    g_phos = theme < 0 || theme > 2 ? 0 : theme;
    WebFree();
    free(g_webBits);
    g_webW = w; g_webH = h;
    g_webBits = (DWORD *)calloc((size_t)w * h, sizeof(DWORD));
    g_web = ScreenNew(0, 0, w, h, w < 400, seed, g_phos);
    if (!g_web || !g_webBits) return;
    SetPool(&g_web->d, group < 0 ? 0 : group, group < 0 ? 1 : 3);
    if (group >= 0) g_web->d.monIdx = group;
    DashStart(&g_web->d);
}

__attribute__((export_name("frame"))) void web_frame(double dt)
{
    if (!g_web || !g_webBits) return;
    if (dt > 0.1) dt = 0.1;
    if (dt < 0) dt = 0;
    ScreenFrame(g_web, dt, g_webBits, g_webW);
    gw_stretch(0, 0, g_webW, g_webH, 0, 0, g_webW, g_webH, g_webBits, g_webW, g_webH, 0);
}
