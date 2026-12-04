# Linux versions

Ops Console and QTerm Workstation for Linux, as programs for [XScreenSaver](https://www.jwz.org/xscreensaver/). They are built from the same panel code as the Windows screensavers, so they look and behave the same: each monitor gets its own panel group, no panel shows on two monitors at once, and the layouts keep rearranging.

## Before you start

- **X11 only.** XScreenSaver does not work in a Wayland session, which is now the default on Ubuntu, Fedora and others. Type `echo $XDG_SESSION_TYPE` in a terminal: it must say `x11`. On Ubuntu, log out, click the gear icon on the login screen and choose **Ubuntu on Xorg**.
- **XScreenSaver must be the program that blanks the screen.** GNOME, KDE Plasma and Cinnamon have their own screen blanking and lock screen, which cannot run add-on screensavers. Install XScreenSaver, turn the desktop's own blanking off (in GNOME: Settings > Power > Screen Blank > Never), and start `xscreensaver --no-splash` when you log in (in GNOME: the Startup Applications program). XScreenSaver's own documentation covers each desktop.

```
sudo apt install xscreensaver      # Debian, Ubuntu, Mint
sudo dnf install xscreensaver      # Fedora
sudo pacman -S xscreensaver        # Arch
```

## Install

1. Download `ScreenSavers-linux-x86_64.tar.gz` from the [releases page](https://github.com/DannyCarlton/ScreenSavers/releases) and unpack it:
   ```
   tar xzf ScreenSavers-linux-x86_64.tar.gz
   cd ScreenSavers-linux-x86_64
   ```
2. Open XScreenSaver's settings once (`xscreensaver-settings`, or `xscreensaver-demo` on older versions) and close it again. This creates `~/.xscreensaver`, the list the next step adds to.
3. Run the installer. It asks for your password (through `sudo`) to copy the two programs and their settings files into XScreenSaver's folders, then adds both to your `~/.xscreensaver` list:
   ```
   sh install.sh
   ```
4. Open XScreenSaver's settings and pick **Ops Console** or **QTerm Workstation**. The Settings button there has the same choices as the Windows Settings dialog.

`sh install.sh --uninstall` removes them again.

The release programs are built on Ubuntu 22.04, so they need a distribution at least that new (Debian 12, Mint 21, Fedora 36 or later). On anything older, build them yourself (below).

## Try it without installing

```
./opsconsole                  full screen on every monitor; any key, click or mouse move quits
./opsconsole -window          in an ordinary window; Esc or Q quits
./qterm -tube amber -window
./opsconsole -help            lists every option
```

| Ops Console | QTerm Workstation |
|---|---|
| `-theme blue`, `green`, `amber` or `red` | `-tube green`, `amber`, `white`, `alternate` or `random` |
| `-speed slow`, `normal` or `fast` | `-speed slow`, `normal` or `fast` |
| `-primary-only` | `-brightness 100`, `75` or `50` |
| | `-no-glow`, `-no-scanlines`, `-no-night-dim`, `-primary-only` |

Both also take `-root` (draw in the window XScreenSaver provides), `-window-id ID`, `-rate N` (frames per second, default 30) and `-verbose` (prints the monitor layout it found).

## Several monitors

XScreenSaver runs a separate copy of the program on each monitor. Each copy works out which monitor it is on (primary first, then left to right, the same order as on Windows) and shows that monitor's panel group: operations on the primary monitor, lab on the second, engineering on the third.

If the panel groups land on the wrong monitors, or every monitor shows the same group, the X server may be describing the monitors wrongly. You can override what it reports with `SCREENSAVER_MONITORS`, listing each monitor as width x height + left + top, primary first:

```
SCREENSAVER_MONITORS="1920x1080+1920+0,1920x1080+0+0,1080x1920+3840+0" ./opsconsole -verbose
```

## Build from source

```
sudo apt install gcc make pkg-config libx11-dev libxrandr-dev libxinerama-dev libcairo2-dev
make linux              # writes build/linux/opsconsole and build/linux/qterm
sh linux/install.sh     # installs them, as above
```

On Fedora the packages are `gcc make pkgconf libX11-devel libXrandr-devel libXinerama-devel cairo-devel`.

`make linux-dist` also packs the programs, their settings files and `install.sh` into `build/ScreenSavers-linux-<machine>.tar.gz`, the same file the GitHub Actions workflow attaches to each release.

## How it works

The panel code in `ops-console/` and `qterm/` is shared with Windows and compiled unchanged.

- `linux/gdilinux.h` re-creates the few Windows drawing calls the panels use (lines, shapes, fills, text, bitmaps, clipping) with [cairo](https://www.cairographics.org/), following the browser version's `docs/gdi.js` call for call.
- `linux/xhost.h` handles X11: it finds or opens the window, works out which monitors the window covers, runs the frame loop and copies each finished frame to the screen.
- `linux/opsconsole_x11.c` and `linux/qterm_x11.c` connect the two and read the options.
- QTerm draws everything in software already, so on Linux it only hands its finished frames to X11.

## Differences from Windows

- The text uses the system's fixed-width font (usually DejaVu Sans Mono) because Consolas is a Windows font. It is slightly wider, so a few labels sit a little closer together.
- Settings live in XScreenSaver's settings window (or on the command line) instead of the registry.

## Tested on

Ubuntu 24.04 with XScreenSaver 6.08, in a virtual X server (Xvfb): full screen, the XScreenSaver daemon running both programs, the small preview size, and three monitors (given with `SCREENSAVER_MONITORS`, because Xvfb cannot report several real ones). Not yet tried on a physical Linux desktop.
