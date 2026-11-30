# Movie Console Screensavers

Two Windows screensavers that fill your monitors with the busy, important-looking, completely meaningless displays you see in movie command centers and old spy films. Every number, map target, log line and dossier is randomly generated.

Both are small, self-contained `.scr` files (no installer, no dependencies), built as 32-bit Win32/GDI programs so they run on 32-bit and 64-bit Windows from XP through 11. Both detect multiple monitors and give each one a different set of panels, and both keep rearranging themselves so nothing sits in one place on the screen.

## Ops Console

A modern blue "command center": wireframe globe that zooms in on random targets, city pursuit map, brain scans, particle clouds, DNA helix, vital signs, fingerprint matching, accelerator ring, network graph, gauges, charts, logs and more.

![Ops Console on three monitors, 45 seconds apart](screenshots/ops-console-3-monitors.png)

More: [Ops Console README](ops-console/README.md)

## QTerm Workstation

A 1980s Unix-style spy-agency workstation in green or amber phosphor: tiled terminal windows, a shell session, ASCII world tracking map, telex printer, dossiers with redactions, cipher decryption, mission countdown, plus a few low-resolution "Hercules" vector graphics (rotating gadget wireframes, globe, oscilloscope) with CRT persistence trails.

![QTerm Workstation in green phosphor](screenshots/qterm-green.png)

More: [QTerm README](qterm/README.md)

## Download

Prebuilt `OpsConsole.scr` and `QTerm.scr` are attached to each [release](../../releases), together with `SHA256SUMS.txt`.

The files are not code-signed, and `.scr` files are a common malware disguise, so Windows SmartScreen or antivirus software may warn about them. You can check a download against the published checksum from a Command Prompt:

```
certutil -hashfile QTerm.scr SHA256
```

or build the files yourself from this source (see below).

## Install

- **Quick:** right-click the `.scr` file and choose **Install**. Windows opens the Screen Saver Settings dialog with it selected.
- **Permanent:** copy the `.scr` file into `C:\Windows`, then choose it in Control Panel > Appearance and Personalization > Personalization > Screen Saver (Windows 7), or Settings > Personalization > Lock screen > Screen saver (Windows 10/11).
- **Try it:** right-click the `.scr` file and choose **Test**. Moving the mouse, clicking or pressing a key exits.

Each screensaver has a **Settings...** button in the Screen Saver Settings dialog (colour theme or phosphor, speed, and whether to run on all monitors).

## Building from source

Requires MinGW-w64 targeting 32-bit Windows.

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

Pushing a tag that starts with `v` (for example `v1.0`) runs the GitHub Actions workflow in `.github/workflows/build.yml`, which builds both screensavers and publishes them as a release.

## Repository layout

```
ops-console/    Ops Console source (C, Win32 GDI) and its README
qterm/          QTerm Workstation source and its README
screenshots/    images used in the READMEs
Makefile        builds both screensavers into build/
.github/        GitHub Actions build and release workflow
```

## License

MIT. See [LICENSE](LICENSE).

These are original works, not affiliated with or endorsed by any film, television or game production. All names, places, people and data shown on screen are fictional or randomly generated.
