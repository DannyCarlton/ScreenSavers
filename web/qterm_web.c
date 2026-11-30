/* Browser entry points for QTerm Workstation (compiled to docs/qterm.wasm). */
#define WEBGDI
#include "../qterm/qterm.c"

static Q *g_web;

/* group: -1 = all windows, 0 = field operations, 1 = technical branch, 2 = intelligence; theme: 0 green, 1 amber */
__attribute__((export_name("init"))) void web_init(int w, int h, int group, int theme, int speed, unsigned seed)
{
    RECT r;
    g_speedIdx = speed < 0 ? 0 : speed > 2 ? 2 : speed;
    g_speed = g_speedIdx == 0 ? 0.6 : (g_speedIdx == 2 ? 1.6 : 1.0);
    SetRect(&r, 0, 0, w, h);
    if (g_web) { int i; for (i = 0; i < MAXWIN; i++) free(g_web->win[i].hb); free(g_web->mapMask); free(g_web); }
    g_web = (Q *)calloc(1, sizeof(Q));
    QInit(g_web, r, w < 400, seed, theme & 1, NULL);
    QSetPool(g_web, group < 0 ? 0 : group, group < 0 ? 1 : 3);
    if (group >= 0) g_web->monIdx = group;
    QStart(g_web);
}

__attribute__((export_name("frame"))) void web_frame(double dt)
{
    if (!g_web) return;
    if (dt > 0.1) dt = 0.1;
    if (dt < 0) dt = 0;
    QUpdate(g_web, dt);
    QRender(NULL, g_web);
}
