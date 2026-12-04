# Movie Console Screensavers

Two screensavers for Windows and Linux that fill your monitors with the busy, important-looking, completely meaningless displays you see in movie command centers and old spy films. Every number, map target, log line and dossier is randomly generated.

**Live demo:** [dannycarlton.github.io/ScreenSavers](https://dannycarlton.github.io/ScreenSavers/) runs both in your browser, compiled to WebAssembly from the same C source.

On Windows both are small, self-contained `.scr` files (no installer, no dependencies), built as 32-bit Win32/GDI programs so they run on 32-bit and 64-bit Windows from XP through 11. On Linux they run under XScreenSaver (see [Linux](#linux)). Both detect multiple monitors and give each one a different set of panels, and both keep rearranging themselves so nothing sits in one place on the screen.

## Ops Console

A modern blue "command center": wireframe globe that zooms in on random targets, city pursuit map, phone call trace, thermal floor plan, orbital ground track, weather radar, molecule model, code scrolling past in 6502 assembly, JavaScript, COBOL, Fortran, Lisp, Pascal and C, DNA helix, vital signs, fingerprint matching, accelerator ring, code cracker, sonar, damage control, seismograph, network graph, gauges, charts, logs and more.

![Ops Console on three monitors, 45 seconds apart](screenshots/ops-console-3-monitors.png)

More: [Ops Console README](ops-console/README.md)

## QTerm Workstation

The same panels as Ops Console, shown the way a 1980s monochrome terminal would have: green, amber or white phosphor, the IBM 8x8 character set, double-line text-mode boxes and a low-resolution "Hercules" picture with tall pixels, a soft glow around every letter, a short phosphor afterglow and scan lines. Brightness can be turned down, and it can dim itself overnight.

![QTerm Workstation in green phosphor](screenshots/qterm-green.png)

More: [QTerm README](qterm/README.md)

## Try it in a browser

The [live demo](https://dannycarlton.github.io/ScreenSavers/) has a menu (it hides after a few seconds; move the mouse to bring it back) for choosing the screensaver, which panel group this screen shows, the colour and the speed, plus a full-screen button (or press F). For several monitors, the "Another monitor" button opens a new window with the next panel group; drag it to the other screen and press F. The settings are kept in the page address, so each monitor's window can be bookmarked.

## Download

Prebuilt `OpsConsole.scr` and `QTerm.scr` (Windows) and `ScreenSavers-linux-x86_64.tar.gz` (Linux) are attached to each [release](../../releases), together with `SHA256SUMS.txt`.

The files are not code-signed, and `.scr` files are a common malware disguise, so Windows SmartScreen or antivirus software may warn about them. You can check a download against the published checksum from a Command Prompt:

```
certutil -hashfile QTerm.scr SHA256
```

or build the files yourself from this source (see below).

## Install

- **Quick:** right-click the `.scr` file and choose **Install**. Windows opens the Screen Saver Settings dialog with it selected.
- **Permanent:** copy the `.scr` file into `C:\Windows`, then choose it in Control Panel > Appearance and Personalization > Personalization > Screen Saver (Windows 7), or Settings > Personalization > Lock screen > Screen saver (Windows 10/11).
- **Try it:** right-click the `.scr` file and choose **Test**. Moving the mouse, clicking or pressing a key exits.

Each screensaver has a **Settings...** button in the Screen Saver Settings dialog (colour theme or phosphor, speed, and whether to run on all monitors; QTerm also has brightness, glow, scanlines and overnight dimming).

## Linux

The Linux versions are XScreenSaver programs built from the same panel code. They need an X11 session (XScreenSaver does not work under Wayland) with XScreenSaver doing the screen blanking instead of the desktop's own. Download `ScreenSavers-linux-x86_64.tar.gz` from a [release](../../releases), unpack it and run `sh install.sh`, then pick **Ops Console** or **QTerm Workstation** in XScreenSaver's settings. Both also run straight from a terminal: `./opsconsole` (full screen) or `./qterm -window`.

Details, options and building: [Linux README](linux/README.md)

## Building from source

The Windows versions require MinGW-w64 targeting 32-bit Windows.

**Linux (Debian/Ubuntu):**

```
sudo apt install gcc-mingw-w64-i686
make
```

**Windows (MSYS2, "MINGW32" shell):**

```
pacman -S make mingw-w64-i686-gcc
make CC=gcc WINDRES=windres
```

The screensavers are written to `build/`. `make checksums` also writes `build/SHA256SUMS.txt`.

`make web` rebuilds the browser version in `docs/` (`ops.wasm`, `qterm.wasm`). It needs clang with WebAssembly support (`sudo apt install clang lld wasi-libc libclang-rt-18-dev-wasm32` on Ubuntu). The browser build compiles the unchanged screensaver code against `web/gdiweb.h`, which forwards each Windows drawing call to `docs/gdi.js` and an HTML canvas. (QTerm draws everything in software, so its browser build only hands finished frames to the canvas.)

`make linux` builds the Linux versions into `build/linux/` (run it on Linux; see the [Linux README](linux/README.md) for the packages it needs).

Pushing a tag that starts with `v` (for example `v1.0`) runs the GitHub Actions workflow in `.github/workflows/build.yml`, which builds the Windows and Linux versions and publishes them as a release.

## Repository layout

```
ops-console/    Ops Console source (C, Win32 GDI) and its README
qterm/          QTerm Workstation source (reuses the ops-console panels) and its README
linux/          Linux build: GDI-to-cairo header, X11 window handling, XScreenSaver settings files, install.sh
web/            browser build glue: GDI-to-canvas header and WebAssembly entry points
docs/           the live demo served by GitHub Pages (page, canvas renderer, compiled .wasm)
screenshots/    images used in the READMEs
Makefile        builds the screensavers into build/ (Windows by default; make linux, make web)
.github/        GitHub Actions build and release workflow
```

## License

MIT. See [LICENSE](LICENSE).

These are original works, not affiliated with or endorsed by any film, television or game production. All names, places, people and data shown on screen are fictional or randomly generated.
