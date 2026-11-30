/* Browser entry points for Ops Console (compiled to docs/ops.wasm). */
#define WEBGDI
#include "../ops-console/opsconsole.c"

static Dash *g_web;
static int g_webTheme = -1;

/* group: -1 = all panels, 0 = operations, 1 = lab, 2 = engineering */
__attribute__((export_name("init"))) void web_init(int w, int h, int group, int theme, int speed, unsigned seed)
{
    RECT r;
    g_speedIdx = speed < 0 ? 0 : speed > 2 ? 2 : speed;
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
    if (theme != g_webTheme) { g_theme = theme & 3; InitTheme(); g_webTheme = theme; }
    SetRect(&r, 0, 0, w, h);
    free(g_web);
    g_web = (Dash *)calloc(1, sizeof(Dash));
    DashInit(g_web, r, w < 400, seed, NULL);
    SetPool(g_web, group < 0 ? 0 : group, group < 0 ? 1 : 3);
    if (group >= 0) g_web->monIdx = group;
    DashStart(g_web);
}

__attribute__((export_name("frame"))) void web_frame(double dt)
{
    if (!g_web) return;
    if (dt > 0.1) dt = 0.1;
    if (dt < 0) dt = 0;
    DashUpdate(g_web, dt);
    DashRender(NULL, g_web);
}
