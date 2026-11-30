# QTerm Workstation

A 1980s Unix-style spy-agency workstation screensaver for Windows, in green or amber phosphor on black: tiled terminal windows with box-drawn borders, ASCII graphics, and a few low-resolution "Hercules" vector graphics with CRT persistence trails. Every log line, dossier, map track and reading is randomly generated.

![QTerm in amber phosphor](../screenshots/qterm-amber.png)

## What it does

- Every 25 to 40 seconds each screen erases itself top to bottom, types a `qmon -reconfigure` command and repaints a new window arrangement row by row, the way a slow serial terminal redraws. There are 11 landscape and 4 portrait arrangements, randomly mirrored, and windows avoid landing where they were.
- The status bar switches between top and bottom, and the whole terminal drifts slowly by a fraction of a character, so nothing stays in one spot.
- 18 window types in three groups:
  - **Field operations:** csh shell session, ASCII world tracking map, telex printer, ASCII sonar, login cracker with ACCESS GRANTED / DENIED banner, mission countdown clock
  - **Technical branch:** rotating gadget wireframes (watch, pen, attache case, satellite) with test sequence, voiceprint oscilloscope, pursuit-car telemetry, RF scanner, octal core dump, workshop prototype queue
  - **Intelligence:** dossiers with redactions and a surveillance photo, cipher decryption, vector globe with orbiting satellite, satellite pass schedule, `top` process monitor, phone-tap transcript
- Monitors are detected automatically:
  - 1 monitor: cycles through all 18 window types.
  - 2 monitors: the main monitor gets Field Operations plus half of Intelligence; the second gets Technical Branch plus the other half.
  - 3 monitors: one group per monitor. A fourth or later monitor reuses a group.

![Three monitors with alternating phosphor, 40 seconds apart](../screenshots/qterm-3-monitors.png)

## Settings

In the Screen Saver Settings dialog, choose **QTerm Workstation** and click **Settings...**

- **Phosphor:** Green on black (P1), Amber on black (P3), Alternate green / amber by monitor, Random each time
- **Animation speed:** Slow, Normal, Fast (also changes how often layouts change)
- **CRT scanlines:** on or off
- **Show on all monitors:** when unchecked, only the main monitor runs (with all 18 window types) and the others go black

Settings are stored in `HKEY_CURRENT_USER\Software\QTermScreensaver`.

## Source files

| File | Contents |
|---|---|
| `qterm.c` | Windows glue: monitor detection, window, settings dialog, entry point |
| `qlayout.h` | window arrangements, erase and redraw transitions, status bar, renderer |
| `qmods_ops.h` | Field operations windows |
| `qmods_tech.h` | Technical branch windows, including the gadget wireframe models |
| `qmods_intel.h` | Intelligence windows |
| `qcommon.h` | character grid, phosphor colours, 3x5 pixel font, graphics buffers, shared state |
| `coast.h` | rough hand-made world coastline outlines for the map and globe |
| `qresource.h`, `qterm.rc`, `qterm.manifest` | settings dialog, screensaver name, version info, DPI awareness |

Build instructions are in the [main README](../README.md#building-from-source).
