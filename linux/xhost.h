/*
 * xhost.h - the X11 side of the Linux screensavers: finds or opens the window, works out which monitors
 * it covers, runs the frame loop and puts each finished frame on screen.
 *
 * The screensaver file that includes this supplies:
 *   static void Saver_Setup(const HostMon *mon, int n, int w, int h, int mini);  - build everything for a w x h picture
 *   static void Saver_Free(void);                                                - throw it away (window was resized)
 *   static void Saver_Frame(double dt, cairo_surface_t *img);                    - advance dt seconds and draw into img
 *   static int  Saver_Option(int argc, char **argv, int i);                      - parse argv[i]; return arguments used, 0 if unknown
 *   static const char *SAVER_USAGE;                                              - its own options, for -help
 *
 * Ways to run (the same as the hacks that come with XScreenSaver):
 *   (no option)        full screen across every monitor until a key, click or mouse move
 *   -root              draw in the window XScreenSaver gives it ($XSCREENSAVER_WINDOW), or on the desktop
 *   -window            in an ordinary resizable window (Esc, Q or closing the window quits)
 *   -window-id <id>    draw in an existing window
 */
#ifndef XHOST_H
#define XHOST_H
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/Xinerama.h>
#include <cairo.h>
#include <cairo-xlib.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <strings.h>
#include <time.h>
#include <X11/keysym.h>

typedef struct {
    int x, y, w, h;   /* part of the picture this monitor shows */
    int idx, count;   /* position among all monitors (primary first, then left to right) and how many there are */
} HostMon;

static void Saver_Setup(const HostMon *mon, int n, int w, int h, int mini);
static void Saver_Free(void);
static void Saver_Frame(double dt, cairo_surface_t *img);
static int Saver_Option(int argc, char **argv, int i);
static const char *SAVER_USAGE;

static Display *hx_dpy;
static Window hx_win;
static int hx_verbose, hx_own, hx_fullscreen, hx_w, hx_h, hx_fps = 30;
static volatile sig_atomic_t hx_quit;

static int hx_xerr(Display *d, XErrorEvent *e)
{
    (void)d;
    if (e->error_code == BadWindow || e->error_code == BadDrawable) exit(0); /* our window was destroyed */
    return 0;
}
static int hx_xioerr(Display *d) { (void)d; exit(0); return 0; }
static void hx_sig(int s) { (void)s; hx_quit = 1; }

static double hx_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* monitors in root coordinates, primary first, then left to right, top to bottom (as on Windows) */
typedef struct { int x, y, w, h, prim; } HxMon;

static int hx_monitors(HxMon *m, int max)
{
    int n = 0, i, j, cnt = 0, ev, er;
    Window root = DefaultRootWindow(hx_dpy);
    const char *ov = getenv("SCREENSAVER_MONITORS");
    /* SCREENSAVER_MONITORS="1920x1080+0+0,1920x1080+1920+0" replaces what the X server reports (first = primary).
       Meant for testing, and for setups where the server reports the monitors wrongly. */
    while (ov && *ov && n < max) {
        int w, h, x, y, used = 0;
        if (sscanf(ov, "%dx%d+%d+%d%n", &w, &h, &x, &y, &used) != 4 || w <= 0 || h <= 0) break;
        m[n].x = x; m[n].y = y; m[n].w = w; m[n].h = h; m[n].prim = n == 0;
        n++;
        ov += used;
        while (*ov == ',' || *ov == ' ') ov++;
    }
    /* Xinerama first: when it is on (older multi-head setups), RandR describes only the first screen.
       On current X servers Xinerama is answered by RandR and lists the same monitors, primary first. */
    if (n == 0 && XineramaQueryExtension(hx_dpy, &ev, &er) && XineramaIsActive(hx_dpy)) {
        XineramaScreenInfo *xi = XineramaQueryScreens(hx_dpy, &cnt);
        for (i = 0; xi && i < cnt && n < max; i++) {
            if (xi[i].width <= 0 || xi[i].height <= 0) continue;
            m[n].x = xi[i].x_org; m[n].y = xi[i].y_org; m[n].w = xi[i].width; m[n].h = xi[i].height; m[n].prim = i == 0;
            n++;
        }
        if (xi) XFree(xi);
    }
    if (n == 0 && XRRQueryExtension(hx_dpy, &ev, &er)) {
        XRRMonitorInfo *mi = XRRGetMonitors(hx_dpy, root, True, &cnt);
        for (i = 0; mi && i < cnt && n < max; i++) {
            if (mi[i].width <= 0 || mi[i].height <= 0) continue;
            m[n].x = mi[i].x; m[n].y = mi[i].y; m[n].w = mi[i].width; m[n].h = mi[i].height; m[n].prim = mi[i].primary;
            n++;
        }
        if (mi) XRRFreeMonitors(mi);
    }
    if (n == 0) {
        m[0].x = m[0].y = 0;
        m[0].w = DisplayWidth(hx_dpy, DefaultScreen(hx_dpy));
        m[0].h = DisplayHeight(hx_dpy, DefaultScreen(hx_dpy));
        m[0].prim = 1;
        n = 1;
    }
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++) {
            int swap = 0;
            if (m[j].prim && !m[i].prim) swap = 1;
            else if (m[i].prim == m[j].prim && (m[j].x < m[i].x || (m[j].x == m[i].x && m[j].y < m[i].y))) swap = 1;
            if (swap) { HxMon t = m[i]; m[i] = m[j]; m[j] = t; }
        }
    return n;
}

/* Which monitors does the window cover? XScreenSaver runs one copy per monitor, each in a window the size
 * of that monitor, so each copy finds just its own monitor here and uses that monitor's panel group.
 * A window that covers no monitor (the preview box, an ordinary window) gets one picture of its own. */
static int hx_layout(HostMon *out, int max)
{
    HxMon m[16];
    int nm = hx_monitors(m, 16), n = 0, i, wx = 0, wy = 0;
    Window child;
    XTranslateCoordinates(hx_dpy, hx_win, DefaultRootWindow(hx_dpy), 0, 0, &wx, &wy, &child);
    for (i = 0; i < nm && n < max; i++) {
        int l = m[i].x > wx ? m[i].x : wx, t = m[i].y > wy ? m[i].y : wy;
        int r = m[i].x + m[i].w < wx + hx_w ? m[i].x + m[i].w : wx + hx_w;
        int b = m[i].y + m[i].h < wy + hx_h ? m[i].y + m[i].h : wy + hx_h;
        if (r - l < 16 || b - t < 16) continue;
        if ((double)(r - l) * (b - t) < 0.5 * (double)m[i].w * m[i].h) continue;
        out[n].x = l - wx; out[n].y = t - wy; out[n].w = r - l; out[n].h = b - t;
        out[n].idx = i; out[n].count = nm;
        n++;
    }
    if (hx_verbose) {
        fprintf(stderr, "window 0x%lx at %d,%d size %dx%d; %d monitor(s):\n", (unsigned long)hx_win, wx, wy, hx_w, hx_h, nm);
        for (i = 0; i < nm; i++) fprintf(stderr, "  #%d %dx%d+%d+%d%s\n", i, m[i].w, m[i].h, m[i].x, m[i].y, m[i].prim ? " primary" : "");
        for (i = 0; i < n; i++) fprintf(stderr, "  drawing monitor #%d at %d,%d size %dx%d\n", out[i].idx, out[i].x, out[i].y, out[i].w, out[i].h);
    }
    if (n == 0) {
        out[0].x = out[0].y = 0; out[0].w = hx_w; out[0].h = hx_h; out[0].idx = 0; out[0].count = 1;
        n = 1;
    }
    return n;
}

static void hx_hideCursor(void)
{
    static char none[8];
    XColor black;
    Pixmap pm = XCreateBitmapFromData(hx_dpy, hx_win, none, 8, 8);
    Cursor c;
    memset(&black, 0, sizeof black);
    c = XCreatePixmapCursor(hx_dpy, pm, pm, &black, &black, 0, 0);
    XDefineCursor(hx_dpy, hx_win, c);
    XFreePixmap(hx_dpy, pm);
}

static void hx_usage(const char *prog)
{
    fprintf(stderr,
        "usage: %s [options]\n"
        "  (no option)       full screen on every monitor; any key, click or mouse move quits\n"
        "  -root             draw in the window XScreenSaver provides (or on the desktop)\n"
        "  -window           run in an ordinary window (Esc or Q quits)\n"
        "  -window-id ID     draw in an existing X window\n"
        "  -rate N           frames per second (default 30)\n"
        "  -verbose          print the window and monitor layout\n"
        "%s", prog, SAVER_USAGE);
}

static int HostRun(int argc, char **argv, const char *title)
{
    int i, root = 0, windowed = 0, mx0 = 0, my0 = 0, mInit = 0, frames = 0, mini = 0;
    Window given = 0;
    Atom wmDelete = 0;
    XWindowAttributes wa;
    cairo_surface_t *img = NULL, *xs = NULL;
    cairo_t *xcr = NULL;
    double last, start;
    HostMon mon[16];
    int nmon;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (a[0] == '-' && a[1] == '-') a++;
        if (!strcmp(a, "-root")) root = 1;
        else if (!strcmp(a, "-window")) windowed = 1;
        else if (!strcmp(a, "-window-id") && i + 1 < argc) given = (Window)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(a, "-rate") && i + 1 < argc) { hx_fps = atoi(argv[++i]); if (hx_fps < 5) hx_fps = 5; if (hx_fps > 120) hx_fps = 120; }
        else if (!strcmp(a, "-verbose")) hx_verbose = 1;
        else if (!strcmp(a, "-h") || !strcmp(a, "-help")) { hx_usage(argv[0]); return 0; }
        else {
            int used = Saver_Option(argc, argv, i);
            if (used > 0) i += used - 1;
            else fprintf(stderr, "%s: ignoring unknown option %s\n", argv[0], argv[i]);
        }
    }

    hx_dpy = XOpenDisplay(NULL);
    if (!hx_dpy) { fprintf(stderr, "%s: cannot open the X display (is DISPLAY set? Wayland-only sessions are not supported)\n", argv[0]); return 1; }
    XSetErrorHandler(hx_xerr);
    XSetIOErrorHandler(hx_xioerr);
    signal(SIGTERM, hx_sig);
    signal(SIGINT, hx_sig);
    signal(SIGHUP, hx_sig);

    if (root && !given) {
        const char *e = getenv("XSCREENSAVER_WINDOW");
        given = e && *e ? (Window)strtoul(e, NULL, 0) : DefaultRootWindow(hx_dpy);
    }
    if (given) {
        hx_win = given;
        XSelectInput(hx_dpy, hx_win, StructureNotifyMask);
    } else {
        int scr = DefaultScreen(hx_dpy);
        XSetWindowAttributes sa;
        unsigned long mask = CWBackPixel | CWEventMask;
        memset(&sa, 0, sizeof sa);
        sa.background_pixel = BlackPixel(hx_dpy, scr);
        sa.event_mask = KeyPressMask | ButtonPressMask | PointerMotionMask | StructureNotifyMask | ExposureMask;
        hx_own = 1;
        if (windowed) {
            hx_w = 1280; hx_h = 720;
        } else {
            hx_fullscreen = 1;
            hx_w = DisplayWidth(hx_dpy, scr);
            hx_h = DisplayHeight(hx_dpy, scr);
            sa.override_redirect = True;
            mask |= CWOverrideRedirect;
        }
        hx_win = XCreateWindow(hx_dpy, RootWindow(hx_dpy, scr), 0, 0, hx_w, hx_h, 0, CopyFromParent, InputOutput, CopyFromParent, mask, &sa);
        XStoreName(hx_dpy, hx_win, title);
        {
            XClassHint ch;
            ch.res_name = argv[0];
            ch.res_class = (char *)title;
            XSetClassHint(hx_dpy, hx_win, &ch);
        }
        wmDelete = XInternAtom(hx_dpy, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(hx_dpy, hx_win, &wmDelete, 1);
        XMapRaised(hx_dpy, hx_win);
        if (hx_fullscreen) {
            hx_hideCursor();
            XSync(hx_dpy, False);
            for (i = 0; i < 20; i++) { /* the window must be viewable before it can grab */
                if (XGrabKeyboard(hx_dpy, hx_win, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) break;
                usleep(50000);
            }
            XGrabPointer(hx_dpy, hx_win, True, ButtonPressMask | PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
        }
    }

    last = start = hx_now();
    while (!hx_quit) {
        double now, dt, wait;
        int resized = 0;

        /* events */
        while (XPending(hx_dpy)) {
            XEvent ev;
            XNextEvent(hx_dpy, &ev);
            switch (ev.type) {
            case ConfigureNotify:
                if (ev.xconfigure.window == hx_win && (ev.xconfigure.width != hx_w || ev.xconfigure.height != hx_h)) resized = 1;
                break;
            case KeyPress:
                if (hx_fullscreen) hx_quit = 1;
                else {
                    KeySym ks = XLookupKeysym(&ev.xkey, 0);
                    if (ks == XK_Escape || ks == XK_q || ks == XK_Q) hx_quit = 1;
                }
                break;
            case ButtonPress:
                if (hx_fullscreen) hx_quit = 1;
                break;
            case MotionNotify:
                if (hx_fullscreen) {
                    if (!mInit) { mx0 = ev.xmotion.x_root; my0 = ev.xmotion.y_root; mInit = 1; }
                    else if (abs(ev.xmotion.x_root - mx0) > 8 || abs(ev.xmotion.y_root - my0) > 8) {
                        if (hx_now() - start > 1.0) hx_quit = 1;
                    }
                }
                break;
            case ClientMessage:
                if ((Atom)ev.xclient.data.l[0] == wmDelete) hx_quit = 1;
                break;
            case DestroyNotify:
                if (ev.xdestroywindow.window == hx_win) hx_quit = 1;
                break;
            }
        }
        if (hx_quit) break;

        /* a window someone else owns can change size without telling us; check now and then */
        if (!img || resized || frames % 30 == 0) {
            if (!XGetWindowAttributes(hx_dpy, hx_win, &wa)) break;
            if (!img || wa.width != hx_w || wa.height != hx_h) {
                if (wa.width < 1 || wa.height < 1) { usleep(100000); continue; }
                if (img) { Saver_Free(); cairo_destroy(xcr); cairo_surface_destroy(xs); cairo_surface_destroy(img); }
                hx_w = wa.width; hx_h = wa.height;
                img = cairo_image_surface_create(CAIRO_FORMAT_RGB24, hx_w, hx_h);
                xs = cairo_xlib_surface_create(hx_dpy, hx_win, wa.visual, hx_w, hx_h);
                xcr = cairo_create(xs);
                cairo_set_operator(xcr, CAIRO_OPERATOR_SOURCE);
                mini = hx_w < 400 || hx_h < 300;
                nmon = hx_layout(mon, 16);
                Saver_Setup(mon, nmon, hx_w, hx_h, mini);
                last = hx_now();
            }
        }

        now = hx_now();
        dt = now - last;
        last = now;
        if (dt > 0.1) dt = 0.1;
        if (dt < 0) dt = 0;
        Saver_Frame(dt, img);
        cairo_set_source_surface(xcr, img, 0, 0);
        cairo_paint(xcr);
        cairo_surface_flush(xs);
        XSync(hx_dpy, False);
        frames++;

        wait = 1.0 / (mini ? 20 : hx_fps) - (hx_now() - now);
        if (wait > 0) usleep((useconds_t)(wait * 1e6));
    }

    if (img) { Saver_Free(); cairo_destroy(xcr); cairo_surface_destroy(xs); cairo_surface_destroy(img); }
    if (hx_own) {
        if (hx_fullscreen) { XUngrabKeyboard(hx_dpy, CurrentTime); XUngrabPointer(hx_dpy, CurrentTime); }
        XDestroyWindow(hx_dpy, hx_win);
    }
    XCloseDisplay(hx_dpy);
    return 0;
}

/* option helpers for Saver_Option */
static int hx_pick(const char *v, const char *const *names, int n)
{
    int i;
    for (i = 0; i < n; i++) if (!strcasecmp(v, names[i])) return i;
    return -1;
}

#endif
